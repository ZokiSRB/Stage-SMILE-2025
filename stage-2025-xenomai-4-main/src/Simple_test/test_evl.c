#include <stdio.h>
#include <evl/sys.h> 

int main() {
    int mode = evl_get_current_mode(); 

    if (mode < 0) {
        printf("Erreur : Impossible de récupérer le mode du thread EVL.\n");
        return 1;
    }

    printf("Mode du thread EVL : %d\n", mode);
    
    return 0;
}