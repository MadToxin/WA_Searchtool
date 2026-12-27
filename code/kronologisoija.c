#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../json_lib/json.h"
#include "../funcs/functions.h"

/*
    Tämä tiedosto funktioineen kysyy käyttäjältä haluaako hän kirjoittaa vuosia näkyviin, suorittaa indexer.c:n vai sulkea tämän.
    Ennen sitä indexerin luoma stuff_index.json-tiedosto käydään rivi kerrallaan läpi, ja sieltä etsitään kaikki json-tiedostot, jotka sisältävät vuosiluvun.
    Vuosiluvut kirjoitetaan tiedoston otsikon kanssa vuodet.csv-tiedostoon.
    Vuosiluvut eivät ole jsonissa kronologisessa järjestyksessä jolloin ne eivät ole myöskään kronologisesti csv-tiedostossa.
    Kronologinen järjestys luodaan luomalla taulukko, johon järjestellään csv:n rivinumerot siihen järjestykseen, että tapahtumien vuodet ovat kronologisessa järjestyksessä.
        Eli siis taulukon indeksissä 0 on rivinumero, joka vastaa vuodet.csv:n riviä, jossa on varhaisin vuosi. Viimeisessä indeksissä on rivinumero, jossa on uusin vuosi.
    
    Kirjoittaminen tapahtuu siten, että ensin etsitään millä taulukon rivillä on ensimmäinen käyttäjän ilmoittaman vuosihaarukan sisään mahtuva tapahtuma ja millä viimeinen.
    Sitten kirjoitetaan tapahtumat yksi kerrallaan, kunnes ollaan edetty ensimmäisestä viimeiseen.
    Käänteiskronologisessa järjestyksessä aloituspisteeksi valitaan loppupää ja lopetuspisteeksi valitaan alkupää, muuten samankaltainen toimintaperiaate.
    
    Mikäli halutaan kirjoittaa kaikki on syötettävä:
        -1 -1 -1 y (/n) // Riippuen haluaako kronologisessa vai käänteiskronologisessa.
    Ensimmäinen on kirjoitettavien lukumäärä
        -1 ohittaa kirjoituksessa kirjoitusrajan, koska määrä ei ikinä saavuta alle 0.
    Toinen on aloitusvuosi
        -1 muuttuu rivinumeroksi 0, jolloin aloitetaan ensimmäisestä rivistä.
    Kolmas on lopetusvuosi
        -1 muutetaan rivinumeroksi 32767, koska se on int:n suurin luku, ja tämä laitos räjähtäisi muutenkin, jos se olisi käypä rivi.
    Neljäs on kronologisuus vai ei
        Y tai y tarkoittaa, että halutaan tulostaa kronologisesti. Kaikilla muilla merkeillä kirjoitetaan käänteiskronologisesti.
*/


////// Vuosilukujen hakemisen ja kirjaamisen funktiot
int vuosiluvunOsuma = 1;

/// Funktio, joka korjaa jsonista otettavan polun toimivaksi // windows on kauhee vehje
void PolunKorjain(char *rivi) { // Kaunis botchi korjaamaan polku
    // Korvataan kenoviivat kauttaviivoilla tää toimii ainakin mulla windowsilla 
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

    // Pöllinnän alku | edit. On tässä edelleen suoraan sulta otettuja kohtia, mutta aika paljon sitä tuli muokattua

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
    struct json_value_s *juuri = json_parse(raw_json, luettu);

    free(raw_json);

    if (juuri == NULL) {
        printf("JSON-tiedoston käsittely epäonnistui!\n");
        return -1;
    }

    // Tän kans on nyt mankeloitu aika painokkaasti... jösses. Kello on 3.34...
    vuosiluvunOsuma = 1;
    int vuosiluku = 0;
    const char *vuosiOs;
    struct json_object_s *objekti = juuri->payload;
    struct json_object_element_s *kentta = objekti->start;
    
    // Käydään läpi kentät ja etsitään päivämäärä ja polku
    while (kentta != NULL) {
        if (strcmp(kentta->name->string, "constructed") == 0 || strcmp(kentta->name->string, "dob") == 0 || strcmp(kentta->name->string, "rankcreation") == 0 || strcmp(kentta->name->string, "foundingDate") == 0 || strcmp(kentta->name->string, "startingDate") == 0) { // :D
            if (kentta->value->type == json_type_string) {
                struct json_string_s *vali = kentta->value->payload; 
                vuosiOs = vali->string; // Asetetaan kaivettu päivämäärä muuttujaan
                vuosiluvunOsuma = 0;
                break;
            }
        }

        kentta = kentta->next; // Siirrtyminen seuraavaan
    }

    // Tarkistetaan löytyikö vuosilukua
    if(vuosiOs == NULL || vuosiluvunOsuma){ // Lopetetaan, jos vuosilukua ei löydetty tai se tuli nullina
        free(juuri);
        fclose(file);
        return -32767; // Virheellisen vuoden merkkinä toimii int:n negatiivinen pää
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
                vuosiluku = vuosiluku*10 + (vuosiOs[i] - '0'); // Vähennetään nolla pois, jotta ascii numerot täsmää numeroihin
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


/// Funktio, joka laskee .csv-tiedoston rivien lukumäärän
    // Ei saa unohtaa, että ensimmäinen rivi on otsikkorivi
int riviLaskin(){
    FILE *tO = fopen("vuodet.csv", "r");

    int riviM = 0;
    char c;
    while((c = fgetc(tO)) != EOF){
        if(c == '\n'){
            riviM++;
        }
    }

    fclose(tO);
    return (riviM -1);
}


/// Funktio, joka siirtää osoittimen haluttuun riviin
int OsSiirtaja(FILE *tO, int rivi){
    fseek(tO, 0, SEEK_SET); // Asetetaan osoitin alkuun

    int osRiv = -1;
    char c;
    while((c = fgetc(tO)) != EOF && osRiv != rivi){ // Kelataan rivejä kunnes saavutetaan oikea rivi tai tiedoston pää
        if(c == '\n'){
            osRiv++;
        }
    }

    if(c == EOF){
        return 1;
    }

    return 0;
}


/// Funktio, joka kaivaa csv:stä tietyltä riviltä vuosiluvun
int CsvVuosiKaivaja(FILE *tO, int rivi){
    int vuosi = 0;

    OsSiirtaja(tO, rivi);

    // Selvitetään rivin pituus ja puolipisteen kohta
    int rivinPit = 0;
    int jako = 0;
    int alku = ftell(tO) -1;
    char c;
    while((c = fgetc(tO)) != '\n'){
        rivinPit++;
        if(c == ';'){
            jako = rivinPit;
        }
    }

    // Siirrytään vuosiluvun alkuun
    fseek(tO, (alku + jako + 1), SEEK_SET);

    while((c = fgetc(tO)) != '\n'){ // Lasketaan vuosi yksittäisistä merkeistä
        vuosi = vuosi*10 + (c - 48);
    }

    return vuosi;
}


/// Funktio, joka luo taulukon, jossa on vuodet.csv:n rivit kronologisessa järjestyksessä (tai ne rivinumerot oikeassa järjestyksessä)
int Jarjestaja(int *kronologinenJarjestys){
    FILE *tO = fopen("vuodet.csv", "r");

    // Lasketaan rivien määrä
    int riviM = riviLaskin();
    
    // Luodaan väliaikainen taulukko, joka sisältää vuosiluvun ja kyseisen vuosiluvun rivinumeron
    int vuosiRivi[riviM][2];
    for(int i = 0; i < riviM; i++){ 
        vuosiRivi[i][0] = CsvVuosiKaivaja(tO, i);
        vuosiRivi[i][1] = i;
    }

    // Järjestellään vuisilukutaulukko
    int vali;
    for(int i = 0; i < riviM -1; i++){
        if(vuosiRivi[i][0] > vuosiRivi[i+1][0]){ // Tää ei ole tosiaankaan turhan nopea, mutta näillä rivimäärillä tää on riittävän hyvä järjestelyalgoritmi
            // Vuosiluvun siirto
            vali = vuosiRivi[i+1][0];
            vuosiRivi[i+1][0] = vuosiRivi[i][0];
            vuosiRivi[i][0] = vali;

            // Rivinumero myös
            vali = vuosiRivi[i+1][1];
            vuosiRivi[i+1][1] = vuosiRivi[i][1];
            vuosiRivi[i][1] = vali;

            i = -1;
        }
    }

    // Asetetaan oikea rivijärjestys kronologinenJärjestys taulukkoon
    for(int i = 0; i < riviM; i++){
        kronologinenJarjestys[i] = vuosiRivi[i][1];
    }

    fclose(tO);
    return 0;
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
    int vuodettomat = 0;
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
        // Kaikki on käyty läpi, kun viimeksi otettu merkki on EOF
        if(c == EOF){
            //printf("EOF\n");
            break;
        }
        fseek(tO, alku, SEEK_SET); // Palautetaan osoitin rivin alkuun


        // Luetaan koko rivi merkkijonoon
        char rivi[rivPit + 2];
        if(fgets(rivi, sizeof(rivi), tO) == NULL){
            printf("\nVirhe tiedoston lukemisessa!");
            return 1;
        }

        // Mää nyt meen ihan puhtaalla uskolla näiden funktioiden kanssa. Ei mitään kunnollista hajua miten nää oikeasti toimii
        //printf("JSON-parserille annettu teksti: %s\n", rivi);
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
        int vuosi = VuosiKaivaja(polku);

        // Kirjoitetaan otsikko ja vuosi tiedostoon, jos artikkeli on vuosimerkitty
        if(vuosi != -32767){ // Virheellisen vuoden merkkinä toimii int:n negatiivinen pää
            CsvKirjottaja(vuosi, otsikko); 
        }
        else{
            vuodettomat++;
        }
    }
    
    fclose(tO);

    printf("Number of articles without a year: %i\n", vuodettomat);
    return 0; // Great succese
}


////// Tulostuksen funktiot

/// Funktio, joka tulostaa sille annetun rivin
void RiviTulostin(int rivi){
    FILE *tO = fopen("vuodet.csv", "r");

    OsSiirtaja(tO, rivi); // Siirrytään haluttuun riviin
    int alku = ftell(tO) -1;

    // Lasketaan rivin ja otsikon pituus
    int rivPit = 0;
    int otsPit = 0;
    int vaihe = 0;
    char c;
    while ((c = fgetc(tO)) != '\n') {
        rivPit++;
        if(c == ';' || vaihe){
            vaihe = 1;
        }
        else{
            otsPit++;
        }
    }
    fseek(tO, alku, SEEK_SET);
    
    // Luetaan koko rivi
    char strRivi[rivPit +4];
    fgets(strRivi, rivPit+2, tO); // Mää en ihan ymmärrä miksi tähän pitää lisätä 2, että se toimii. Mitenkä toi ylempi merkinlaskenta muka hajoaa ja laskee aina 2 liian vähän?

    char otsikko[otsPit];
    
    // Erotellaan otsikko ja vuosiluku
    int vuosi = 0;
    for(int i = 0; i <= rivPit; i++){
        if(i <= otsPit){
            otsikko[i] = strRivi[i];
        }
        else if(strRivi[i] == ';'){
            otsikko[i] = '\0';
        }
        else{
            vuosi = vuosi*10 + (strRivi[i] - 48);
        }
    }
    fclose(tO);

    // Tulostetaan rivi
    printf("%s | %i\n", otsikko, vuosi);
}


/// Funktio, joka tulostaa artikkelit vuosilukunsa mukaan ohjeistetusti
    // Kuinka monta artikkelia näytetään (kaikki vai vaan osa)
    // Vanhimmasta uusimpaan, uusimmasta vanhimpaan
int Tulostaja(int monta, int krono, int mista, int mihin, int *jarjestys){
    printf("\n");
    int riviM = riviLaskin();

    // Tarkastetaan millä rivillä alku ja loppu kohdat sijaitsevat
    FILE *tO = fopen("vuodet.csv", "r");
    // Selvitetään mistän rivi
    for(int i = 0; i < riviM; i++){
        int vali = CsvVuosiKaivaja(tO, jarjestys[i]);
        if(vali >= mista){ // Jos järjestyksessä käyty vuosiluku on suurempi kuin haluttu alotusvuosi, on se haluttu aloitusrivi
            mista = i;
            break;
        }
    }
    // Selvitetään mihin rivi
    if(mihin == 32767){
        mihin = riviM;
    }
    else{
        for(int i = 0; i < riviM; i++){
            int vali = CsvVuosiKaivaja(tO, jarjestys[i]);
            if(vali > mihin){ // Jos järjestyksessä käyty vuosiluku on suurempi kuin haluttu lopetusvuosi, on se haluttu lopetusrivi
                mihin = i;
                break;
            }
        }
    }    
    fclose(tO);

    // Tulostaminen
    if(krono){
        int i = mista;
        while((i - mista) != monta && i != mihin && i != riviM){ 
            RiviTulostin(jarjestys[i]);
            i++;
        }
    }
    else{
        int i = mihin;
        while((mihin - i) != monta && i != mista && i != 0){ 
            RiviTulostin(jarjestys[i-1]);
            i--;
        }
    }
    printf("\n");
}



int kronologisoijaMain(){
    printf("\nFor this to work properly, indexer must have been run\n");
    Lapikayja();

    // Luodaan järjestelyä varten tarvittava taulukko
    int riviM = riviLaskin();
    int *kronologinenJarjestys = malloc(riviM * (sizeof(int)));
    Jarjestaja(kronologinenJarjestys);

    if(kronologinenJarjestys == NULL){
        printf("Virhe muistin varauksessa\n");
        free(kronologinenJarjestys);
        return 1;
    }

    // Toiminnan valitsin
    int valinta = 2;
    int suorita = 1;
    int monta = -1;
    char kronoC = 'n';
    int krono = 1;
    int mista = 0;
    int mihin = -1;
    while(suorita){
        // Toiminnan kysyminen
        printf("Do you want to:\n1) Print files\n2) Run indexer because you forgot\n3) Close this window\n");
        while(scanf(" %i", &valinta) != 1);


        switch(valinta){
            case 1: // Tulostusvaihtoehto
            // Kysytään käyttäjältä kuinka monta tulostetaan, mista tulostetaan ja kronologisesti vai ei
            printf("How many do you want to print? (-1 = all)\n");
            scanf(" %i", &monta);
            printf("Starting from where and ending where? ([from] [to]) (-1 -1 = all)\n");
            scanf(" %i %i", &mista, &mihin);
            printf("Do you want to print in chronological order? (y/n))\n");
            scanf(" %c", &kronoC);
            if(kronoC == 'y' || kronoC == 'Y'){
                krono = 1;
            }
            else{
                krono = 0;
            }

            if(mista == -1){ // Mikäli halutaan koko väliltä, asetetaan rajat bittirajoihin
                mista = -32767;
            }
            if(mihin == -1){
                mihin = 32767;
            }

            Tulostaja(monta, krono, mista, mihin, kronologinenJarjestys);
            break;

            case 2: // Suorita indexer-funktio 
            while(getc(stdin) != '\n');
            reader_main();

            // Suoritetaan uudestaan vuosilukujen hakija (lapikäyjä)
            Lapikayja();
            free(kronologinenJarjestys); // Vapautetaan vanha väärä
            int riviM = riviLaskin();
            int *kronologinenJarjestys = malloc(riviM * (sizeof(int)));
            Jarjestaja(kronologinenJarjestys);

            if(kronologinenJarjestys == NULL){
                printf("Virhe muistin varauksessa\n");
                free(kronologinenJarjestys);
                return 1;
            }
            break;

            case 3: // Lopeta ohjelman suorittaminen
            suorita = 0;
            break;
        }
    }

    free(kronologinenJarjestys);
    return 0;
}