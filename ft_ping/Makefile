NAME := ft_ping
CC := cc
CFLAGS := -Wall -Wextra -Werror
CPPFLAGS := -Iincludes

SRC := src/main.c src/resolve.c src/packet.c src/loop.c src/reply.c src/stats.c
OBJ := $(SRC:.c=.o)

all: bonus

mandatory: .ft_ping-mandatory
	cmp -s $< $(NAME) || (cp $< $<.tmp && mv -f $<.tmp $(NAME))

bonus: .ft_ping-bonus
	cmp -s $< $(NAME) || (cp $< $<.tmp && mv -f $<.tmp $(NAME))

.ft_ping-mandatory: $(OBJ) src/parse_mandatory.o
	$(CC) $(LDFLAGS) $^ -lm $(LDLIBS) -o $@

.ft_ping-bonus: $(OBJ) src/parse.o
	$(CC) $(LDFLAGS) $^ -lm $(LDLIBS) -o $@

src/parse_mandatory.o: src/parse.c includes/ft_ping.h Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) -DFT_PING_MANDATORY -c $< -o $@

src/%.o: src/%.c includes/ft_ping.h Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) src/parse.o src/parse_mandatory.o

fclean: clean
	rm -f $(NAME) .ft_ping-mandatory .ft_ping-bonus .ft_ping-mandatory.tmp .ft_ping-bonus.tmp

re: fclean
	$(MAKE) all

.NOTPARALLEL: all mandatory bonus
.PHONY: all mandatory bonus clean fclean re
