#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include "../json_lib/json.h"

int main(void) // the index machine
{

    FILE *f = fopen("G:\\Documents\\Texts\\worlda\\World-Stellar Journey-f13\\articles\\Landmark-Terminus Station-d8f.json", "rb");
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET); /* same as rewind(f); */

    char *string = malloc(fsize + 1);
    fread(string, fsize, 1, f);
    fclose(f);

    string[fsize] = 0;

    struct json_value_s *root = json_parse(string, strlen(string));

    struct json_object_s* object = json_value_as_object(root);

    free(string);
    free(root);
}