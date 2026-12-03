#include <stdio.h>
#include <stdlib.h>
int *inverso(int *v, int n);

int main(){
    int n;
    printf("Digite o tamanho do vetor: ");
    scanf("%d", &n);
    int *v = malloc(n * sizeof(int));
    for(int i = 0; i < n; i++){
        printf("Digite o elemento %d: ", i + 1);
        scanf("%d", &v[i]);
    }
    int *inv = inverso(v, n);
    for(int i = 0; i < n; i++){
        printf("%d ", inv[i]);
    }
    free(v);
    free(inv);
}

int *inverso(int *v, int n){
    int *inverso = malloc(n * sizeof(int));
    for(int i = n; i > 0; i--){
        inverso[n - i] = v[i - 1];
    }
    return inverso;
}
