CLIBS="./glad/src/glad.o -lglfw"
CFLAGS="-Wall -Wextra -Werror -I./glad/include"

set -uxe
gcc $CFLAGS philo.c $CLIBS -o philo
