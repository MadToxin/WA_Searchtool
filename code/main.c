#include <stdio.h>
#include  "../json_lib/json.h"
#include "../funcs/functions.h"
//vittu mitä paskaa
//compile with "gcc code/main.c code/indexer.c -o exes/[programnimi]" koska ne riippu toisistaan jne jne

//man its the main i dunno what to tell you
int main(void)
{
    int choice = 0;

    printf("Choose program to run:\n1) Indexer (necessary for the other functions)\n2) Chronologizer\n3) Category Listing\n");
    //tähän lisää sit kun tulee
    scanf("%i", &choice);
    while ((getchar()) != '\n');

    int keep_going = 0;
    while(keep_going == 0){
        switch(choice)
        {
            case 1:
            reader_main();
            keep_going = 1;
            break;

            case 2:
            kronologisoijaMain();
            keep_going = 1;
            break;

            case 3:
            categorizer();
            keep_going = 1;
            break;
        }
    }

    return(0);
}