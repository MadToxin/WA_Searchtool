#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../json_lib/json.h"

////// Vuosilukujen hakemisen ja kirjaamisen funktiot

void PolunKorjain(char *rivi) { // Kaunis botchi korjaamaan polun
    // Korvataan kenoviivat kauttaviivoilla
    for (int i = 0; rivi[i] != '\0'; i++) {
        if (rivi[i] == '\\') {
            rivi[i] = '/';
        }
    }
}

/// Funktio, joka alustaa vuodet.csv tiedoston
void CsvAlustus(){
    FILE *tO = fopen("vuodet.csv", "w");
    fprintf(tO, "otsikko;vuosi\n");
    fclose(tO);
}

/// Funktio, joka avaa annetun tiedoston ja kaivaa sieltä vuosiluvun
    // Tarkastetaan kaikki vaihtoehdot (constructed, dob, rankcreation, foundingDate, startingDate)
    // Vois periaatteessa olla viisas ja katsoa mikä tiedostotyyppi, mutta samantien vaan kattoo löytyykö mikään noista... :D
int VuosiKaivaja(const char *polku){

    // Pöllinnän alku

    FILE *file = fopen(polku, "r");

    if (file == NULL)
    { // tarkistetaan onko oikea sijainti
        return (1);
    }


    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    rewind(file);

    char *raw_json = malloc(length + 1);

    if (raw_json == NULL) {
        fclose(file);
        return -1;
    }

    size_t luettu = fread(raw_json, 1, length, file);

    if (luettu != (size_t)length) {
        free(raw_json);
        fclose(file);
        return -1;
    }

    raw_json[luettu] = '\0';

    fclose(file);

    //json pelleilyä: ensin parsitaan teksti
    struct json_value_s *juuri =
    json_parse(raw_json, luettu);

    free(raw_json);

    if (juuri == NULL) {
        printf("JSON-tiedoston käsittel* epäonnistui!\n");
        return -1;
    }

    // Tän kans on nyt mankeloitu aika painokkaasti... jösses. Kello on 3.34...

    int vuosiluku = 0;
    const char *vuosiOs;
    struct json_object_s *objekti = juuri->payload;
    struct json_object_element_s *kentta = objekti->start;
    
    // Käydään läpi kentät ja etsitään päivämäärä ja polku
    while (kentta != NULL) {
        if (strcmp(kentta->name->string, "constructed") == 0 && strcmp(kentta->name->string, "dob") == 0 && strcmp(kentta->name->string, "rankcreation") == 0 && strcmp(kentta->name->string, "foundingDate") == 0 && strcmp(kentta->name->string, "startingDate") == 0) { // :D
            if (kentta->value->type == json_type_string) {
                struct json_string_s *vali = kentta->value->payload; 
                vuosiOs = vali->string; // Asetetaan kaivettu päivämäärä muuttujaan
                break;
            }
        }

        kentta = kentta->next; // Siirrtyminen seuraavaan
    }

    // Tarkistetaan löytyikö vuosilukua
    if(vuosiOs == NULL){
        free(juuri);
        fclose(file);
        return -32767; // Palautetaan int:n negatiivinen pääty merkkinä löytämättömyydestä. Jos vuosi on tätä pienempi, nii tää hajois muutenkin
    }


    // Parsitaan päivämäärästä ulos vain vuosiluku
    // Pitäisi aina olla formaatissa pp.kk.vvvv tai vain vvvv
    int pist = 0;
    for(int i = 0; vuosiOs[i] != '\0'; i++){ // Lasketaan pisteiden määrä
        if(vuosiOs[i] == '.'){
            pist++;
        }
    }

    if(pist == 0){ // Jos pisteitä ei ole, vuosi muuttuu helposti numeroksi
        vuosiluku = atoi(vuosiOs);
    }
    else{
        for(int i = 0; vuosiOs[i] != '\0' && vuosiOs[i] != '\n'; i++){ // Muutetaan vuosi numeroksi yksi kerrallaan, jos pisteitä on
            if(pist == 0){
                vuosiluku = vuosiluku*10 + vuosiOs[i] - 48; // Vähennetään nolla pois, jotta ascii numerot täsmää numeroihin
            }
            else if(vuosiOs[i] == '.'){ // käydään päivämäärän kirjaimet yksitellen läpi, kunnes ollaan päästy lopun vuosilukuun
                pist--;                
            }
        }
    }


    free(juuri);
    fclose(file);
    return vuosiluku;
}


/// Funktio, joka kirjottaa vuosiluvun .csv-tiedostoon
void CsvKirjottaja(int vuosi, const char *otsikko){
    FILE *tO = fopen("vuodet.csv", "a");
    fprintf(tO, "%s;%i\n", otsikko, vuosi);

    fclose(tO);
} 


/// Funktio, joka käy läpi kaikki stuff_index.json:in artikkelit vuosilukuja varten
int Lapikayja(){ // Miks tätä nyt kutsuis
    CsvAlustus();
    FILE *tO = fopen("stuff_index.json", "r");

    if(tO == NULL){
        printf("\nVirhe tiedoston avaamisessa");
        exit(EXIT_FAILURE);
    }
    
    // Silmukka, jotta käydään läpi kaikki rivit
    while(1){
        const char *otsikko;
        const char *polku;
        int alku = ftell(tO);

        // Lasketaan rivin pituus
        int rivPit = 0;
        int c;
        while ((c = fgetc(tO)) != '\n' && c != EOF) {
            rivPit++;
        }
        fseek(tO, alku, SEEK_SET); // Palautetaan osoitin rivin alkuun


        // Luetaan koko rivi merkkijonoon
        char rivi[rivPit + 2];
        if(fgets(rivi, sizeof(rivi), tO) == NULL){
            printf("\nVirhe tiedoston lukemisessa!");
            exit(EXIT_FAILURE);
        }

        // Mää nyt meen ihan puhtaalla uskolla näiden funktioiden kanssa. Ei mitään kunnollista hajua miten nää oikeasti toimii
        printf("SON-parserille annettu*teksti: %s\n", rivi);
        PolunKorjain(rivi);
        struct json_value_s *juuri = json_parse(rivi, strlen(rivi));
        if (juuri == NULL) {
            printf("JSON-rivin käsittely epäonnistui!\n");
            continue;
        }

        if (juuri->type != json_type_object) {
            free(juuri);
            continue;
        }
        struct json_object_s *objekti = juuri->payload;
        struct json_object_element_s *kentta = objekti->start;

        
        // Käydään läpi kentät ja etsitään otsikko ja polku
        while (kentta != NULL) {
            if (strcmp(kentta->name->string, "title") == 0) {
                if (kentta->value->type == json_type_string) {
                    struct json_string_s *vali = kentta->value->payload; 
                    otsikko = vali->string; // Asetetaan kaivettu otsikko muuttujaan
                }
            }
            else if (strcmp(kentta->name->string, "path") == 0) {
                if (kentta->value->type == json_type_string) {
                    struct json_string_s *vali = kentta->value->payload; 
                    polku = vali->string; // Asetetaan kaivettu polku muuttujaan
                }
            }

            kentta = kentta->next; // Siirrtyminen seuraavaan
        }
        // Nyt siis on tietty polku ja sitä vastaava otsikko selvillä.
        // Seuraavaksi pitäisi löytää polkua vastaavan tiedoston vuosi ja kirjoittaa se, jos se on olemassa.
        printf("Testi ennen vuosikaivajaa\n");
        int vuosi = VuosiKaivaja(polku); ///////////////////////////////////////////////////////// TÄNNEN-NÄIN SITÄ JÄÄTIIN VIRHEEN KANSSA
        printf("Testi vuosikaivajan jälkeen\n");
        printf("Vuosi: %i\n", vuosi);

        // Kirjoitetaan otsikko ja vuosi tiedostoon, jos artikkeli on vuosimerkitty
        if(vuosi != -32767){
            CsvKirjottaja(vuosi, otsikko); 
        }

        // Kaikki on käyty läpi, kun viimeksi otettu merkki on EOF
        if(c == EOF){
            break;
        }
    }
    
    fclose(tO);
    return 0; // Great succese
}


////// Tulostuksen funktiot

/// Funktio, joka kysyttäessä tulostaa artikkelit vuosilukunsa mukaan
    // Kuinka monta artikkelia näytetään (kaikki  vai vaan osa)
    // Vanhimmasta uusimpaan, uusimmasta vanhimpaan
    
    // Vain tietty ajanjakso




int main(){
    Lapikayja();
}