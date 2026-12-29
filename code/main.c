#include <stdio.h>
#include  "../json_lib/json.h"
#include "../funcs/functions.h"
//vittu mitä paskaa
//compile with "gcc code/main.c code/indexer.c -o exes/[programnimi]" koska ne riippu toisistaan jne jne

//man its the main i dunno what to tell you
int main(void)
{
    int choice = 0;

    while (1)
    {
        printf("Choose program to run:\n1) Indexer (necessary for the other functions)\n2) Chronologizer\n3) Category Listing\n0) Quit\n");
        // tähän lisää sit kun tulee
        scanf("%i", &choice);
        while ((getchar()) != '\n');
            switch (choice)
            {
            case 0:
                return (0);

            case 1:
                reader_main();
                printf("\n");
                break;

            case 2:
                kronologisoijaMain();
                printf("\n");
                break;

            case 3:
                categorizer();
                printf("\n");
                break;
            }
    }
}