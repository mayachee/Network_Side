NAME = ft_malcolm
CC = cc
CFLAGS = -Wall -Wextra -Werror -std=c99
OBJ = src/main.o

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ) $(LDLIBS)

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean
	$(MAKE) all

.PHONY: all clean fclean re
