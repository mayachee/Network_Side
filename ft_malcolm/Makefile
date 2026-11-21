NAME = ft_malcolm
CC = cc
PYTHON = python3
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

test: $(NAME)
	$(PYTHON) tests/test_cli.py ./$(NAME)

.PHONY: all clean fclean re test
