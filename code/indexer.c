#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include "../json_lib/json.h"

int reader(char str[]) // häpeilemättä kopioitu laskareista
{
    int endpoint = 0;
    // Tätä funktiota käytetään syötteen lukemiseen
    int i = 0; // indeksi, monenteenko taulukon alkioon luetaan
    while (1 == 1)
    {
        // luetaan rivinvaihtoon asti
        str[i] = getchar(); // merkataan merkki merkkijonoon oikealle paikalle
        if (str[i] == '\n')
        {
            endpoint = i;
            return (endpoint);
        }
        i++; // siirrytään seuraavaan kohtaan kirjoittamaan
    }
}

int json_reader_writer(char filepath[], FILE *index_loc) //lukee annetun json-tiedoston ja kirjoittaa id:n, nimen, ja sijainnin indeksiin
{
    FILE *file = fopen(filepath, "r");

    if (file == NULL)
    { // tarkistetaan onko oikea sijainti
        return (1);
    }


    fseek(file, 0, SEEK_END);
    int length = ftell(file) + 1;
    fseek(file,0,SEEK_SET);

    char raw_json[length];
    //const char raw_json[] = "{\"a\" : true, \"b\" : [false, null, \"foo\"]}";
    //char raw_json[] = "{\"id\": \"3eec8397-132b-4a4d-8fea-1edadcf633fd\"}";

    fprintf(index_loc, "{");

    int count = 0;
    while(file != NULL && count < 2)
    {
        //täyttä string-jankkia
        //TL;DR: tehään vähän mitä sattuu että saadaan välilyönnit edestä pois ja oikeeseen formaattiin
        //nyt on yks arvo ja sen nimi tallessa tekstinä
        fgets(raw_json, length, file);

        raw_json[3] = '{';
        raw_json[strlen(raw_json)-2] = '}';
        raw_json[strlen(raw_json)-1] = 0;

        char raw_json_nospace[strlen(raw_json) + 1];

        int found_bracket = 0;
        int j = 0;
        for(int i = 0;i < strlen(raw_json);i++)
        {
            if(raw_json[i] != ' ' && found_bracket == 0)
            {
                raw_json_nospace[j] = raw_json[i];
                j++;
            }
            else if(found_bracket == 1)
            {
                raw_json_nospace[j] = raw_json[i];
                j++;
            }
            if(raw_json[i] == '{')
            {
                found_bracket = 1;
            }
        }

        for(int i = j; i < strlen(raw_json_nospace);i++)
        {
            raw_json_nospace[i] = 0;
        }

        if(raw_json_nospace[0] == '}')
        {
            raw_json_nospace[0] = '{';
            raw_json_nospace[1] = '}';
            
        }
        //json-format sopiva string valmis

        /*
        Noi exportin json-filut on pikkusen eri formaatissa kun mitä json.h vaatii (plus fgets on perseestä), 
        joten tämä systeemi yllä saa niistä oikean formaatin, käytä pois
        */

        //json pelleilyä: ensin parsitaan teksti
        struct json_value_s* root = json_parse(raw_json_nospace, strlen(raw_json_nospace));

        if(root != NULL)
        {
            //otetaan objektina
            struct json_object_s *parsed_json_obj = json_value_as_object(root);

            //tark. jos tyhjä (koska jos jsonissa ei ole tavaraa, seuraavat funktiot paskoo ittensä)
            if(parsed_json_obj->start != NULL){
                //otetaan irti tarpeelliset
                struct json_object_element_s *obj_id = parsed_json_obj->start;
                struct json_string_s* use_obj_value = json_value_as_string(obj_id->value);
                struct json_string_s* use_obj_name = obj_id->name;
                //vittu mitä
                //nyt on arvo ja sen nimi olemassa ja tallessa

                //print
                    if(use_obj_value != NULL && strcmp(use_obj_name->string,"title") == 0)
                    {
                        fprintf(index_loc, "\"title\": \"");
                        fprintf(index_loc, use_obj_value->string);
                
                        fprintf(index_loc, "\", ");  
                        count++;
                    }
                    if(use_obj_value != NULL && strcmp(use_obj_name->string,"id") == 0)
                    {
                        fprintf(index_loc, "\"id\": \"");
                        fprintf(index_loc, use_obj_value->string);
                
                        fprintf(index_loc, "\", ");  
                        count++;
                    }
                    else if(use_obj_value == NULL)
                    {
                        fprintf(index_loc, "\"No ");
                        fprintf(index_loc, use_obj_name->string);
                        fprintf(index_loc, " exists\", ");
                    }
            }
        }

        free(root);
    }

    fprintf(index_loc, "\"path\": \"");
    fprintf(index_loc, filepath);
    fprintf(index_loc, "\"}\n"); 

    fclose(file);
    return(0);

    /*
    Tästä nyt tulee semmonen filu, että jokainen eri esine ja niiden tiedot on omana json-pakettina, jossa on "title", "id", ja "path"
    normaalisti varmaan paska tapa tehdä ja ei varsinaisesti kunnollinen, mutta fgets lukee newlineen asti eli siitä tulee vaan se mitä tarvii
    vitun json.h, rasittavan tarkka
    */
}

int indexer(char address[], char dir_address[], FILE *index_loc) //rakennetaan referenssi-indeksikasatiedosto
{
    char temp_address[256] = {0};
    strcpy(temp_address, address);
    strcat(temp_address, "/");
    strcat(temp_address, dir_address);
    
    DIR *address_dir = opendir(temp_address);
    if (address_dir == NULL)
    { // tarkistetaan onko oikea sijainti
        printf("Bad directory");
        return (0);
    }

    struct dirent *file_loc = readdir(address_dir);

    char temp_useaddress[256] = {0};

    while(file_loc = readdir(address_dir)) //luetaan hommat
    {
        //konkatenointihommia
        strcpy(temp_useaddress, temp_address);
        strcat(temp_useaddress, "/");
        strcat(temp_useaddress, file_loc->d_name); 

        //heitetään lukufunktiolle
        if(!(strcmp(file_loc->d_name, "..") == 0 || strcmp(file_loc->d_name, ".") == 0))
        {
            json_reader_writer(temp_useaddress, index_loc);
        }
    }

    printf("Added ");
    printf(dir_address);
    printf(" to file\n");

    closedir(address_dir);
}

int reader_main(void) // the index machine
{
    printf("Give export folder location (using \"/\"):");
    char str[256] = {0};

    int end = 0;
    end = reader(str); // Tämä funktio lukee käyttäjän syötteen

    char real_address[end + 1];
    for (int i = 0; i <= end; i++)
    {
        real_address[i] = str[i];
    }
    real_address[end] = 0;
    //char test_address[] = "/home/madtoxin/Downloads/World-Stellar Journey-2026-11-04/World-Stellar Journey-f13";

    FILE *index = fopen("stuff_index.json", "w");

    if (index == NULL)
    { // tarkistetaan onko oikea sijainti
        printf("Unable to create index\n");
        return (0);
    }

    DIR *address = opendir(real_address);
    // int *address_mem = malloc(address);

    if (address == NULL)
    { // tarkistetaan onko oikea sijainti
        printf("Bad directory\n");
        return (0);
    }
    else
    {
        //printf(test_address);
    }

    closedir(address);

    fprintf(index, "\nArticles:\n");

    indexer(real_address, "articles", index);

    fprintf(index, "\nCategories:\n");

    indexer(real_address, "categories", index);

    printf("Created index successfully.\n");

    fclose(index);
}