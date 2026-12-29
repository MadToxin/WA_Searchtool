#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include "../json_lib/json.h"

int into_file = 0;

struct json_value_s *file_reader(char path[])//lukee json_tiedoston täysin ja väsää siitä root-structin
{
    //varastettu netistä, ei toiminu, kiitos gpt kun parantelit
    char *buffer = 0;
    long json_l;
    FILE *parent_json_file = fopen(path, "rb");

    //ettii lopun ja merkkaa pituuden
    fseek(parent_json_file, 0, SEEK_END);
    json_l = ftell(parent_json_file);
    rewind(parent_json_file);
    //malloc malloc
    buffer = malloc((size_t)json_l + 1);

    size_t bytes_read = fread(buffer, 1, (size_t)json_l, parent_json_file);
    buffer[bytes_read] = '\0';

    fclose(parent_json_file);

    //parsitaan rootti
    struct json_value_s *root = json_parse(buffer, strlen(buffer));

    //tark
    if (root == NULL)
    {
        printf("Error\n");
        return (0);
    }

    free(buffer);

    return (root);
}

int category_printer(int path_len, char path[path_len], int depth) //jumalatonta json-säätämistä, jotta saadaan rekursioden rekursio
{
    //perus json
    struct json_value_s *root = file_reader(path);
    struct json_object_s *parsed_json_obj = json_value_as_object(root);
    struct json_object_element_s *obj = parsed_json_obj->start;
    struct json_string_s *obj_name = obj->name;

    //kaivetaan kategorian children-osio
    while (strcmp(obj_name->string, "children") != 0)
    {
        if(obj->next == NULL)
        {
            return(0);
        }
        obj = obj->next;
        obj_name = obj->name;
    }

    /*
        children-osio on tehty arrayna childrenin alle, ja jokainen arrayn elementti on oma oma json-pätkä, missä tietoja
        tässä siis mennään viiden tuhannen eri askeleen läpi että saadaan tietyn lapsen tiedot jota käyttää
    */
    // hyi helvetti
    struct json_array_s *children = json_value_as_array(obj->value);
    struct json_array_element_s *child_value = children->start;

    while (child_value != NULL)
    {
        //eli otetaan yhden children-elementin DOM, ja otetaan sieltä täys json-mankeli, ja alkaa alusta vittu jeeee
        struct json_value_s *extracted = json_extract_value(child_value->value);
        struct json_object_s *parsed_children_subsection = json_value_as_object(extracted);
        struct json_object_element_s *chld_obj = parsed_children_subsection->start;
        struct json_string_s *chld_name = chld_obj->name;

        //etitään id
        while (strcmp(chld_name->string, "id") != 0)
        {
            chld_obj = chld_obj->next;
            chld_name = chld_obj->name;
        }

        //avataan indeksi (while-loopin sisällä jee)
        FILE *index = fopen("stuff_index.json","r");

        if (index == NULL)
        {
            printf("\nError: No index exists.\n");
        }

        char comp_string[256] = {0};
        int loc_found = 0;

        // etitään categories-kohta (taas)
        while (loc_found == 0)
        {
            fgets(comp_string, 256, index);
            if (strcmp(comp_string, "Categories:\n") == 0)
            {
                loc_found = 1;
            }
        }

        char use_str[256] = {0};

        //otetaan yksi line
        // tässä siis etsitään alakategoria id:n perusteella ja heitetään se tähän samaan funktioon rekursioimaan
        // tähän tarvitaan siis polku, mikä saadaan indeksistä
        while (fgets(use_str, sizeof(use_str), index) != NULL)
        {
            // vejetään newline irti
            use_str[strcspn(use_str, "\r\n")] = 0;
            struct json_value_s *root_indexsearch = json_parse(use_str, strlen(use_str));
            if (root == NULL)
            {
                printf("Error in index\n");
                return (0);
            }

            // json json (nyt siis indeksistä)
            struct json_object_s *parsed_json_obj = json_value_as_object(root_indexsearch);
            struct json_object_element_s *obj = parsed_json_obj->start;
            struct json_string_s *obj_name = obj->name;

            while (strcmp(obj_name->string, "id") != 0) // id
            {
                obj = obj->next;
                obj_name = obj->name;
            }

            //otetaan indeksistä revitty id talteen sekä halutun alakategorian id
            struct json_string_s *id_value = json_value_as_string(obj->value);
            struct json_string_s *chld_id_value = json_value_as_string(chld_obj->value);

            while (strcmp(chld_name->string, "title") != 0)
            {
                chld_obj = chld_obj->next;
                chld_name = chld_obj->name;
            }
            //otetaan nimi talteen

            struct json_string_s *cat_name_value = json_value_as_string(chld_obj->value);

            if (strcmp(id_value->string, chld_id_value->string) == 0)
            {

                // kierretään path-osaan
                while (strcmp(obj_name->string, "path") != 0)
                {
                    obj = obj->next;
                    obj_name = obj->name;
                }

                //tulostetaan näitä jotenkin kissan näkösiä niin paljon kun ollaan rekursoitu
                //inception reference
                for (int i = 0; i < depth; i++)
                {
                    printf("|__> ");
                }
                printf("%s\n", cat_name_value->string);

                //chud_path lmao
                //heitetään indeksistä saatu alakansion polku uudestaan tälle funktiolle, joten se toistaa ettimisen \n
                //kunnes ei löydy alafunktioita enää
                struct json_string_s *chld_path = json_value_as_string(obj->value);
                category_printer(chld_path->string_size, chld_path->string, depth + 1);
            }

            //resetoidaan structit
            chld_obj = parsed_children_subsection->start;
            chld_name = chld_obj->name;
            obj = parsed_json_obj->start;
            free(root_indexsearch);
        }

        child_value = child_value->next;
        fclose(index);
    }

    free(root);
}

int index_reader(FILE *index) //this reads the index
{
    char use_str[256] = {0};

    while(fgets(use_str, sizeof(use_str), index) != NULL)
    {
        //vejetään newline irti
        use_str[strcspn(use_str, "\r\n")] = 0;
        struct json_value_s* root = json_parse(use_str, strlen(use_str));
        if(root == NULL)
        {
            printf("Error in index\n");
            return(0);
        }

        //json json
        struct json_object_s *parsed_json_obj = json_value_as_object(root);
        struct json_object_element_s *obj = parsed_json_obj->start;
        struct json_string_s* obj_name = obj->name;

        //kierretään path-osaan
        while(strcmp(obj_name->string,"path") != 0)
        {
            obj = obj->next;
            obj_name = obj->name;
        }

        //revitään polku ja katotaan onko se ylin kategoria
        struct json_string_s *value = json_value_as_string(obj->value);

        struct json_value_s *root_2 = file_reader(value->string);

        struct json_object_s *parsed_json_obj_2 = json_value_as_object(root_2);
        struct json_object_element_s *obj_2 = parsed_json_obj_2->start;
        struct json_string_s* obj_name_2 = obj_2->name;

        while(strcmp(obj_name_2->string,"title") != 0)
        {
            obj_2 = obj_2->next;
            obj_name_2 = obj_2->name;
        }
        
        //otetaan categorian nimi talteen
        struct json_string_s *cat_title_obj = json_value_as_string(obj_2->value);

        //kierretään path-osaan
        while(strcmp(obj_name_2->string,"parent") != 0)
        {
            obj_2 = obj_2->next;
            obj_name_2 = obj_2->name;
        }
        if(obj_2->value->payload == NULL)
        {
            printf("%s\n",cat_title_obj->string);
            category_printer(strlen(value->string), value->string, 1);
        }


        free(root);
        free(root_2);
    }
}

int categorizer(void) // the category maker machine
{
    FILE *index = fopen("stuff_index.json","r");
    
    if(index == NULL)
    {
        printf("\nError: No index exists.\n");
    }

    char comp_string[256] = {0};
    int loc_found = 0;

    //etitään categories-kohta
    while(loc_found == 0)
    {
        fgets(comp_string, 256, index);
        if(strcmp(comp_string,"Categories:\n") == 0)
        {
            loc_found = 1;
        }
    }

    printf("Print in terminal or onto file?\n1) in terminal\n2) on file\n\n");
    int choice = 0;
    scanf("%i", &choice);
    while ((getchar()) != '\n');

    switch (choice)
    {
    case 1:
        into_file = 0;
        index_reader(index);
        break;

    case 2:
        into_file = 1;
        index_reader(index);
        break;
    }
    return(0);
}