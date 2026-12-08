NAME = codexion

SRCS = src/main.c src/errors.c src/parser.c \
	   src/cleanup.c src/coder_actions.c \
	   src/coder_take.c src/coder.c \
	   src/heap_1.c src/heap_2.c \
	   src/init.c src/log.c \
	   src/sync.c src/time_utils.c \
	   src/monitor.c src/threads.c

OBJS = $(patsubst %.c, %.o,$(SRCS))

# The include directory
INC_DIR = includes

# The compiler to be used
CC = cc

# The compiler flags to be used
CFLAGS = -Wall -Wextra -Werror -pthread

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