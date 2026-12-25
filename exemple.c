#include <stdio.h>
#include <string.h>

int main(void) {
    int n;
    int i;
    int r;
    printf("Entrez un nombre : \n");
    scanf("%d", &n);
    for (i = 1; i <= 10; i += 1) {
        r = n * i;
        printf("%d\n", r);
    }
    return 0;
}
