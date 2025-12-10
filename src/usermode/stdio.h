#include <stdint.h>
struct FBAttribute
{
    int color;
    int len;
    int Atcursor;
};
char get();
void gets(char *buf);
void puts(char *buf);
int fread(uint32_t request);