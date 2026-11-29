#include "ft_ping.h"

static volatile sig_atomic_t g_stop;

static void handle_sigint(int signal_number)
{
	(void)signal_number;
	g_stop = 1;
}

static double elapsed_milliseconds(const struct timespec *start,
	const struct timespec *end)
{
	time_t seconds;
	long nanoseconds;

	seconds = end->tv_sec - start->tv_sec;
	nanoseconds = end->tv_nsec - start->tv_nsec;
	return (double)seconds * 1000.0 + (double)nanoseconds / 1000000.0;
}

struct s_probe
{
	struct timespec sent_at;
	int pending;
};

static void print_icmp_error(const struct icmphdr *header, size_t length,
	const struct sockaddr_in *target, const struct sockaddr_in *sender,
	uint16_t identifier, const struct s_probe *probes)
{
	const uint8_t *quoted;
	struct ip original_ip;
	struct icmphdr original_icmp;
	size_t ip_length;
	const char *message;
	char source[INET_ADDRSTRLEN];

	if (header->type == ICMP_DEST_UNREACH)
		message = "Destination Unreachable";
	else if (header->type == ICMP_TIME_EXCEEDED)
		message = "Time to live exceeded";
	else if (header->type == ICMP_REDIRECT)
		message = "Redirect";
	else if (header->type == ICMP_PARAMETERPROB)
		message = "Parameter Problem";
	else
		return;
	if (length < sizeof(*header) + sizeof(original_ip))
		return;
	quoted = (const uint8_t *)header + sizeof(*header);
	memcpy(&original_ip, quoted, sizeof(original_ip));
	ip_length = (size_t)original_ip.ip_hl * 4;
	if (original_ip.ip_v != 4 || ip_length < sizeof(original_ip)
		|| length < sizeof(*header) + ip_length + sizeof(original_icmp)
		|| original_ip.ip_p != IPPROTO_ICMP
		|| original_ip.ip_dst.s_addr != target->sin_addr.s_addr)
		return;
	memcpy(&original_icmp, quoted + ip_length, sizeof(original_icmp));
	if (original_icmp.type != ICMP_ECHO
		|| ntohs(original_icmp.un.echo.id) != identifier
		|| !probes[ntohs(original_icmp.un.echo.sequence)].pending)
		return;
	if (inet_ntop(AF_INET, &sender->sin_addr, source, sizeof(source)))
		printf("From %s: icmp_seq=%u %s\n", source,
			ntohs(original_icmp.un.echo.sequence), message);
}

static int configure_socket(int socket_fd, const struct s_ping_options *options)
{
	unsigned char timestamp[40];

	if (options->bypass_route
		&& setsockopt(socket_fd, SOL_SOCKET, SO_DONTROUTE,
			&(int){1}, sizeof(int)) < 0)
	{
		perror("ft_ping: SO_DONTROUTE");
		return -1;
	}
	if (setsockopt(socket_fd, IPPROTO_IP, IP_TTL, &options->ttl,
			sizeof(options->ttl)) < 0)
	{
		perror("ft_ping: IP_TTL");
		return -1;
	}
	if (options->ip_timestamp)
	{
		memset(timestamp, 0, sizeof(timestamp));
		timestamp[0] = IPOPT_TIMESTAMP;
		timestamp[1] = sizeof(timestamp);
		timestamp[2] = 5;
		timestamp[3] = 0;
		if (setsockopt(socket_fd, IPPROTO_IP, IP_OPTIONS, timestamp,
				sizeof(timestamp)) < 0)
		{
			perror("ft_ping: IP_OPTIONS");
			return -1;
		}
	}
	return 0;
}

static void set_timeout(struct timeval *timeout, double seconds)
{
	timeout->tv_sec = (time_t)seconds;
	timeout->tv_usec = (suseconds_t)((seconds - (double)timeout->tv_sec)
			* 1000000.0);
}

int run_ping(const struct s_ping_options *options,
	const struct sockaddr_in *address)
{
	struct sigaction action;
	struct sockaddr_in sender;
	struct timespec sent_at;
	struct timespec received_at;
	struct s_probe *probes;
	struct s_probe *probe;
	double remaining;
	double deadline_left;
	double next_send;
	int result;
	struct timespec now;
	struct timespec started_at;
	struct timeval timeout;
	fd_set read_set;
	struct ip *ip_header;
	struct icmphdr *icmp_header;
	size_t packet_length;
	uint8_t *packet;
	uint8_t received_packet[65536];
	char text[INET_ADDRSTRLEN];
	socklen_t sender_length;
	ssize_t received_size;
	int socket_fd;
	int ready;
	unsigned int transmitted;
	unsigned int replies;
	uint16_t identifier;
	uint16_t sequence;
	uint16_t reply_sequence;
	double *rtt;

	packet_length = sizeof(struct icmphdr) + options->packet_size;
	packet = malloc(packet_length);
	rtt = malloc(sizeof(*rtt));
	probes = calloc((size_t)UINT16_MAX + 1, sizeof(*probes));
	if (packet == NULL || rtt == NULL || probes == NULL)
	{
		perror("ft_ping: malloc");
		free(packet);
		free(rtt);
		free(probes);
		return 1;
	}
	socket_fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	if (socket_fd < 0)
	{
		perror("ft_ping: socket");
		free(packet);
		free(rtt);
		free(probes);
		return 1;
	}
	if (configure_socket(socket_fd, options) != 0)
	{
		close(socket_fd);
		free(packet);
		free(rtt);
		free(probes);
		return 1;
	}
	memset(&action, 0, sizeof(action));
	action.sa_handler = handle_sigint;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGINT, &action, NULL) < 0)
	{
		perror("ft_ping: sigaction");
		close(socket_fd);
		free(packet);
		free(rtt);
		free(probes);
		return 1;
	}
	if (inet_ntop(AF_INET, &address->sin_addr, text, sizeof(text)) == NULL)
	{
		perror("ft_ping: inet_ntop");
		close(socket_fd);
		free(packet);
		free(rtt);
		free(probes);
		return 1;
	}
	printf("PING %s (%s): %u data bytes\n", options->target, text,
		options->packet_size);
	clock_gettime(CLOCK_MONOTONIC, &started_at);
	identifier = (uint16_t)getpid();
	sequence = 0;
	transmitted = 0;
	replies = 0;
	result = 0;
	next_send = 0.0;
	while (!g_stop)
	{
		double elapsed;
		uint16_t last_sequence;

		clock_gettime(CLOCK_MONOTONIC, &now);
		elapsed = elapsed_milliseconds(&started_at, &now);
		deadline_left = (double)options->deadline * 1000.0 - elapsed;
		if (options->deadline && deadline_left <= 0.0)
			break;
		last_sequence = (uint16_t)(sequence - 1);
		if (transmitted && options->flood && elapsed >= next_send
			&& probes[last_sequence].pending)
			printf("#");
		if (transmitted < options->preload || elapsed >= next_send)
		{
			if (build_echo_request(packet, packet_length, htons(identifier),
					htons(sequence), options) != 0)
			{
				result = 1;
				break;
			}
			icmp_header = (struct icmphdr *)packet;
			icmp_header->checksum = htons(icmp_header->checksum);
			clock_gettime(CLOCK_MONOTONIC, &sent_at);
			if (sendto(socket_fd, packet, packet_length, 0,
					(const struct sockaddr *)address, sizeof(*address)) < 0)
			{
				if (errno != EINTR || !g_stop)
				{
					perror("ft_ping: sendto");
					result = 1;
				}
				break;
			}
			probes[sequence].sent_at = sent_at;
			probes[sequence].pending = 1;
			sequence++;
			transmitted++;
			next_send = elapsed_milliseconds(&started_at, &sent_at)
				+ (options->flood ? options->timeout * 1000.0 : 1000.0);
			continue;
		}
		remaining = next_send - elapsed;
		if (options->deadline && remaining > deadline_left)
			remaining = deadline_left;
		set_timeout(&timeout, remaining / 1000.0);
		FD_ZERO(&read_set);
		FD_SET(socket_fd, &read_set);
		ready = select(socket_fd + 1, &read_set, NULL, NULL, &timeout);
		if (ready < 0 && errno != EINTR)
		{
			perror("ft_ping: select");
			result = 1;
			break;
		}
		if (ready <= 0 || g_stop)
			continue;
		sender_length = sizeof(sender);
		received_size = recvfrom(socket_fd, received_packet,
			sizeof(received_packet), 0, (struct sockaddr *)&sender,
			&sender_length);
		if (received_size < 0)
		{
			if (errno != EINTR)
				perror("ft_ping: recvfrom");
			continue;
		}
		if ((size_t)received_size < sizeof(struct ip))
			continue;
		ip_header = (struct ip *)received_packet;
		if (ip_header->ip_hl < 5
			|| (size_t)received_size < (size_t)ip_header->ip_hl * 4
				+ sizeof(struct icmphdr))
			continue;
		icmp_header = (struct icmphdr *)(received_packet
				+ ip_header->ip_hl * 4);
		if (icmp_header->type != ICMP_ECHOREPLY)
		{
			if (options->verbose)
				print_icmp_error(icmp_header,
					(size_t)received_size - ip_header->ip_hl * 4,
					address, &sender, identifier, probes);
			continue;
		}
		reply_sequence = ntohs(icmp_header->un.echo.sequence);
		probe = &probes[reply_sequence];
		if (ntohs(icmp_header->un.echo.id) != identifier || !probe->pending)
			continue;
		clock_gettime(CLOCK_MONOTONIC, &received_at);
		double reply_time = elapsed_milliseconds(&probe->sent_at, &received_at);
		if (reply_time > options->timeout * 1000.0)
			continue;
		if (replies > 0)
		{
			double *new_rtt = realloc(rtt, sizeof(*rtt) * ((size_t)replies + 1));

			if (new_rtt == NULL)
			{
				perror("ft_ping: realloc");
				result = 1;
				break;
			}
			rtt = new_rtt;
		}
		probe->pending = 0;
		rtt[replies++] = reply_time;
		if (!options->flood)
			printf("%zu bytes from %s: icmp_seq=%u ttl=%u time=%.3f ms\n",
				(size_t)received_size - ip_header->ip_hl * 4, text,
				reply_sequence, ip_header->ip_ttl, reply_time);
		else
		{
			printf("\b \b");
			if (reply_sequence == last_sequence)
				next_send = elapsed;
		}
	}
	if (options->flood)
		printf("\n");
	printf("--- %s ping statistics ---\n", options->target);
	print_statistics(transmitted, replies, rtt, replies);
	close(socket_fd);
	free(packet);
	free(rtt);
	free(probes);
	return result;
}
