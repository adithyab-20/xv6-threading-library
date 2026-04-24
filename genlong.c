#include "types.h"
#include "user.h"

int
main(int argc, char *argv[])
{
  int i;
  char c = 'A';

  // Print 1000 'A' characters
  for (i = 0; i < 1000; i++) {
    if (write(1, &c, 1) != 1) {
      printf(2, "genlong: write error\n");
      exit();
    }
  }

  // Print newline
  c = '\n';
  if (write(1, &c, 1) != 1) {
    printf(2, "genlong: write error\n");
    exit();
  }

  // Print second line
  printf(1, "Done\n");
  
  exit();
}