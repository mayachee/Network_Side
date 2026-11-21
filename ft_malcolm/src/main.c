#include <stdio.h>
#include <string.h>

struct endpoint
{
	unsigned char ip[4];
	unsigned char mac[6];
};

static int parse_ipv4(const char *s, unsigned char ip[4])
{
	unsigned int octet;
	int digits;
	int i;

	for (i = 0; i < 4; ++i)
	{
		octet = 0;
		digits = 0;
		if (s[0] == '0' && s[1] >= '0' && s[1] <= '9')
			return 0;
		while (*s >= '0' && *s <= '9' && digits < 3)
		{
			octet = octet * 10 + (unsigned int)(*s++ - '0');
			++digits;
		}
		if (!digits || octet > 255 || *s != (i == 3 ? '\0' : '.'))
			return 0;
		ip[i] = (unsigned char)octet;
		if (i != 3)
			++s;
	}
	return 1;
}

static int hex_value(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

static int parse_mac(const char *s, unsigned char mac[6])
{
	int high;
	int low;
	int i;

	if (strlen(s) != 17)
		return 0;
	for (i = 0; i < 6; ++i)
	{
		high = hex_value(s[i * 3]);
		low = hex_value(s[i * 3 + 1]);
		if (high < 0 || low < 0 || (i < 5 && s[i * 3 + 2] != ':'))
			return 0;
		mac[i] = (unsigned char)(high * 16 + low);
	}
	return 1;
}

static int parse_endpoint(char **args, struct endpoint *endpoint)
{
	if (!parse_ipv4(args[0], endpoint->ip))
	{
		fprintf(stderr, "ft_malcolm: invalid IPv4 address (%s)\n", args[0]);
		return 0;
	}
	if (!parse_mac(args[1], endpoint->mac))
	{
		fprintf(stderr, "ft_malcolm: invalid MAC address (%s)\n", args[1]);
		return 0;
	}
	return 1;
}

static int inspect_frame(const char *path, const struct endpoint *source,
	const struct endpoint *target)
{
	const unsigned char broadcast[] = {255, 255, 255, 255, 255, 255};
	const unsigned char arp_request[] = {8, 6, 0, 1, 8, 0, 6, 4, 0, 1};
	unsigned char frame[42];
	FILE *file;
	size_t length;
	int read_error;

	file = fopen(path, "rb");
	if (!file)
	{
		perror(path);
		return 1;
	}
	length = fread(frame, 1, sizeof(frame), file);
	read_error = ferror(file);
	if (fclose(file) != 0 || read_error || length != sizeof(frame))
	{
		fprintf(stderr, "ft_malcolm: cannot read a complete frame header\n");
		return 1;
	}
	if (memcmp(frame, broadcast, sizeof(broadcast)) == 0
		&& memcmp(frame + 12, arp_request, sizeof(arp_request)) == 0
		&& memcmp(frame + 6, target->mac, sizeof(target->mac)) == 0
		&& memcmp(frame + 22, target->mac, sizeof(target->mac)) == 0
		&& memcmp(frame + 28, target->ip, sizeof(target->ip)) == 0
		&& memcmp(frame + 38, source->ip, sizeof(source->ip)) == 0)
		puts("Matching broadcast ARP request.");
	else
		puts("No matching broadcast ARP request.");
	return 0;
}

int main(int argc, char **argv)
{
	struct endpoint source;
	struct endpoint target;

	if (argc != 5 && argc != 6)
	{
		fprintf(stderr, "Usage: %s source_ip source_mac target_ip target_mac"
			" [raw_ethernet_frame]\n", argv[0]);
		return 1;
	}
	if (!parse_endpoint(argv + 1, &source)
		|| !parse_endpoint(argv + 3, &target))
		return 1;
	if (argc == 6)
		return inspect_frame(argv[5], &source, &target);
	puts("IPv4 and MAC arguments are valid.");
	return 0;
}
