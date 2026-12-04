NAME = codexion

SRCS = src/main.c src/errors.c src/parser.c

OBJS = $(patsubst %.c, %.o,$(SRCS))

# The include directory
INC_DIR = includes

# The compiler to be used
CC = cc

# The compiler flags to be used
CFLAGS = -Wall -Wextra -Werror

%.o: %.c
	$(CC) $(CFLAGS) -I $(INC_DIR) -c $< -o  $@

all: $(NAME)

$(NAME): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@

clean:
	$(RM) $(OBJS)

fclean: clean
	$(RM) $(NAME)

re: fclean all

.PHONY: all clean fclean re