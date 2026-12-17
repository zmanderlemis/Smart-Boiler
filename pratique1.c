#define LED_VERTE      PORTC.B0
#define LED_JAUNE      PORTC.B1
#define RES_CHAUFFE    PORTC.B2
#define ELECTROVANNE   PORTC.B3
#define LED_ROUGE      PORTC.B4
#define BUZZER         PORTC.B5
#define LED_COMPTEUR   PORTC.B6

#define ACTIF_HAUT     1
#define BTN_URGENCE    PORTB.B0
#define BTN_START      PORTB.B4
#define BTN_STOP       PORTB.B5
#define BTN_RESET      PORTB.B6
#define BTN_HISTO      PORTB.B7

#define GIE            INTCON.B7
#define INTE           INTCON.B4
#define RBIE           INTCON.B3
#define INTF           INTCON.B1
#define RBIF           INTCON.B0
#define NOT_RBPU       OPTION_REG.B7
#define INTEDG         OPTION_REG.B6

// ---- NOUVEAU : TIMER0 en mode compteur (bouton sur RA4/T0CKI) ----
#define T0IE           INTCON.B5
#define T0IF           INTCON.B2
#define T0CS           OPTION_REG.B5
#define T0SE           OPTION_REG.B4
#define PSA            OPTION_REG.B3
#define NB_APPUIS      10
#define DUREE_LED      200

// ---- S5 : adresses EEPROM ----
#define ADR_CYCLES     0x00
#define ADR_SURCH      0x01
#define ADR_REMPL      0x02

#define ETAT_REPOS        0
#define ETAT_MARCHE       1
#define ETAT_SURCHAUFFE   2
#define ETAT_URGENCE      3

#define AFF_REPOS         0
#define AFF_REMPLISSAGE   1
#define AFF_NIVEAU_BAS    2
#define AFF_CHAUFFAGE     3
#define AFF_EAU_CHAUDE    4
#define AFF_SURCHAUFFE    5
#define AFF_URGENCE       6


sbit LCD_RS at RD0_bit;
sbit LCD_EN at RD1_bit;
sbit LCD_D4 at RD4_bit;
sbit LCD_D5 at RD5_bit;
sbit LCD_D6 at RD6_bit;
sbit LCD_D7 at RD7_bit;

sbit LCD_RS_Direction at TRISD0_bit;
sbit LCD_EN_Direction at TRISD1_bit;
sbit LCD_D4_Direction at TRISD4_bit;
sbit LCD_D5_Direction at TRISD5_bit;
sbit LCD_D6_Direction at TRISD6_bit;
sbit LCD_D7_Direction at TRISD7_bit;

unsigned char i;
unsigned int niveau;
unsigned int temp;
char txt[7];

unsigned char etat = ETAT_REPOS;
unsigned char aff = 0xFF;
unsigned char aff_prec = 0xFF;

char remplissage = 1;
char chauffe = 1;
char fonctionnement = 0;

// Variables indicatrices ISR -> programme principal
char flag_urgence = 0;
char flag_start = 0;
char flag_stop = 0;
char flag_reset = 0;
char flag_t0 = 0;
char flag_histo = 0;

// ---- S5 : historique (copie en RAM des donnees EEPROM) ----
unsigned short nb_chauf = 0;
unsigned short nb_surch = 0;
unsigned short nb_remp  = 0;
unsigned short v_hist;
unsigned char k;

// Position (ligne, colonne) des 3 valeurs sur l'ecran HISTORIQUE (en ROM)
const unsigned char H_LIG[3] = {1, 2, 2};
const unsigned char H_COL[3] = {14, 5, 14};

unsigned char duree_led = 0;

unsigned char portb_prec;

// ---- Commande des sorties (fonction : ecrite une seule fois -> code plus petit) ----
void SORTIES(char v, char j, char r, char res, char ev, char buz) {
    GIE = 0;
    LED_VERTE    = v;
    LED_JAUNE    = j;
    LED_ROUGE    = r;
    RES_CHAUFFE  = res;
    ELECTROVANNE = ev;
    BUZZER       = buz;
    if(flag_urgence) {
        RES_CHAUFFE  = 0;
        ELECTROVANNE = 0;
        BUZZER       = 1;
    }
    GIE = 1;
}

// ---- Copie d'un texte stocke en ROM vers la RAM (economise la RAM du PIC) ----
// La fonction ne touche PAS au LCD (regle S1) : l'appel Lcd_Out reste dans le main.
char ligne[17];
char* TXTE(const char *s) {
    char n = 0;
    while(s[n] != 0 && n < 16) {
        ligne[n] = s[n];
        n++;
    }
    ligne[n] = 0;
    return ligne;
}

// ---- S5 : ecriture d'une donnee dans l'EEPROM ----
void Sauver(unsigned short adr, unsigned short val) {
    EEPROM_Write(adr, val);
    Delay_ms(20);
}

// ---- S5 : lecture d'une donnee de l'EEPROM ----
unsigned short Lire(unsigned short adr) {
    return EEPROM_Read(adr);
}

// ---- S5 : recuperation au demarrage (EEPROM vierge = 0xFF -> 0) ----
unsigned short Restaurer(unsigned short adr) {
    unsigned short v;
    v = Lire(adr);
    if(v == 0xFF) {
        v = 0;
        Sauver(adr, 0);
    }
    return v;
}

// ---- S5 : +1 et sauvegarde (bloque a 254 car 255 = EEPROM vierge) ----
unsigned short Incrementer(unsigned short adr, unsigned short n) {
    if(n < 254) n++;
    Sauver(adr, n);
    return n;
}

void interrupt() {
    unsigned char portb_act;
    unsigned char fronts;

    // ---- Source 1 : RB0/INT -> ARRET D'URGENCE ----
    if(INTE && INTF) {
        RES_CHAUFFE = 0;
        ELECTROVANNE = 0;
        BUZZER = 1;
        flag_urgence = 1;
        INTF = 0;
    }

    // ---- Source 2 : changement d'etat RB4..RB7 ----
    if(RBIE && RBIF) {
        portb_act = PORTB;

        if(ACTIF_HAUT)
            fronts = (~portb_prec) & portb_act;
        else
            fronts = portb_prec & (~portb_act);

        if(fronts & 0x10) flag_start = 1;
        if(fronts & 0x20) flag_stop  = 1;
        if(fronts & 0x40) flag_reset = 1;
        if(fronts & 0x80) flag_histo = 1;

        portb_prec = portb_act;
        RBIF = 0;
    }

    // ---- Source 3 (NOUVEAU) : debordement TMR0 -> 10 appuis sur RA4 ----
    // Pas de Delay_ms ici : l'ISR doit etre tres courte, sinon
    // l'arret d'urgence serait bloque pendant 2 s !
    if(T0IE && T0IF) {
        TMR0 = 246;
        flag_t0 = 1;
        T0IF = 0;
    }
}


void main() {

    TRISA = 0xFF;
    TRISB = 0b11110001;
    TRISC = 0x00;
    TRISD = 0x00;

    PORTA = 0x00;
    PORTC = 0x00;
    PORTD = 0x00;

    ADCON1 = 0x80;
    ADC_Init();

    if(ACTIF_HAUT) {
        NOT_RBPU = 1;
        INTEDG   = 1;
    } else {
        NOT_RBPU = 0;
        INTEDG   = 0;
    }

    // ---- S5 : recuperation de l'historique au demarrage ----
    nb_chauf = Restaurer(ADR_CYCLES);
    nb_surch = Restaurer(ADR_SURCH);
    nb_remp  = Restaurer(ADR_REMPL);

    // ---- NOUVEAU : TIMER0 en mode compteur ----
    T0CS = 1;
    T0SE = 1;
    PSA  = 1;

    Lcd_Init();
    Lcd_Cmd(_LCD_CLEAR);
    Lcd_Cmd(_LCD_CURSOR_OFF);
    Lcd_Out(1, 1, TXTE("Ouverture..."));

    for(i = 0; i < 3; i++) {
        LED_VERTE = 1; LED_JAUNE = 1; LED_ROUGE = 1;
        Delay_ms(500);
        LED_VERTE = 0; LED_JAUNE = 0; LED_ROUGE = 0;
        Delay_ms(500);
    }

    // ---- Configuration des interruptions ----
    portb_prec = PORTB;
    INTF = 0;
    RBIF = 0;
    TMR0 = 246;
    T0IF = 0;
    INTE = 1;
    RBIE = 1;
    T0IE = 1;
    GIE  = 1;

    while(1) {

        // ---------- ACQUISITION ADC ----------
        temp   = ((unsigned long)ADC_Read(0) * 500 + 511) / 1023;
        niveau = ((unsigned long)ADC_Read(1) * 100 + 511) / 1023;

        if(niveau < 20)  remplissage = 1;
        if(niveau >= 80) remplissage = 0;
        if(temp >= 60)   chauffe = 0;
        if(temp < 55)    chauffe = 1;

        // ---------- TRAITEMENT DES EVENEMENTS (par priorite) ----------

        // 1) Arret d'urgence (RB0/INT)
        if(flag_urgence) {
            flag_urgence = 0;
            etat = ETAT_URGENCE;
        }

        // 2) Surchauffe (surveillance permanente)
        if(temp >= 90 && etat != ETAT_URGENCE)
            etat = ETAT_SURCHAUFFE;

        // 3) RESET (RB6)
        //    - pendant une alerte : retour au repos seulement en securite (S3)
        //    - sinon : remise a zero de l'historique (S5)
        if(flag_reset) {
            flag_reset = 0;
            if(etat == ETAT_SURCHAUFFE || etat == ETAT_URGENCE) {
                if(temp < 60 && niveau >= 80 && BTN_URGENCE != ACTIF_HAUT)
                    etat = ETAT_REPOS;

            }
            else {
                nb_chauf = 0;
                nb_surch = 0;
                nb_remp  = 0;
                for(k = 0; k < 3; k++)
                    Sauver(k, 0);
                Lcd_Cmd(_LCD_CLEAR);
                Lcd_Out(1, 1, TXTE("HISTORIQUE"));
                Lcd_Out(2, 1, TXTE("REMIS A ZERO"));
                Delay_ms(1000);
                aff_prec = 0xFF;
            }
        }

        // 4) STOP (RB5)
        if(flag_stop) {
            flag_stop = 0;
            if(etat == ETAT_MARCHE)
                etat = ETAT_REPOS;
        }

        // 5) START (RB4) : uniquement depuis le repos
        if(flag_start) {
            flag_start = 0;
            if(etat == ETAT_REPOS) {
                etat = ETAT_MARCHE;
                fonctionnement = 0;
                remplissage = (niveau < 80) ? 1 : 0;
                chauffe     = (temp < 60) ? 1 : 0;
            }
        }

        // 6) NOUVEAU : 10 appuis sur RA4 -> la LED change d'etat pendant 2 s
        if(flag_t0) {
            flag_t0 = 0;
            if(duree_led == 0) {
                LED_COMPTEUR = !LED_COMPTEUR;
                duree_led = DUREE_LED;
            }
        }

        // ---------- COMMANDE DES ACTIONNEURS ----------
        if(etat == ETAT_URGENCE) {
            aff = AFF_URGENCE;
            SORTIES(0, 0, !LED_ROUGE, 0, 0, 1);
        }
        else if(etat == ETAT_SURCHAUFFE) {
            aff = AFF_SURCHAUFFE;
            SORTIES(0, 0, !LED_ROUGE, 0, 0, 1);
        }
        else if(etat == ETAT_REPOS) {
            aff = AFF_REPOS;
            SORTIES(1, 0, 0, 0, 0, 0);
        }
        else {  // ETAT_MARCHE
            if(remplissage == 1 && fonctionnement == 0) {
                aff = AFF_REMPLISSAGE;
                SORTIES(0, 1, 0, 0, 1, 0);
            }
            else if(remplissage == 1) {
                aff = AFF_NIVEAU_BAS;
                SORTIES(0, 1, 0, 0, 1, 0);
            }
            else if(chauffe == 1) {
                fonctionnement = 1;
                aff = AFF_CHAUFFAGE;
                SORTIES(0, 0, 1, 1, 0, 0);
            }
            else {
                fonctionnement = 1;
                aff = AFF_EAU_CHAUDE;
                SORTIES(1, 0, 0, 0, 0, 0);
            }
        }

        // ---------- S5 : SAUVEGARDE DES EVENEMENTS DANS L'EEPROM ----------
        if(aff != aff_prec) {
            // cycle de chauffage termine : CHAUFFAGE -> EAU CHAUDE OK
            if(aff == AFF_EAU_CHAUDE && aff_prec == AFF_CHAUFFAGE)
                nb_chauf = Incrementer(ADR_CYCLES, nb_chauf);
            // nouvelle alerte de surchauffe
            if(aff == AFF_SURCHAUFFE)
                nb_surch = Incrementer(ADR_SURCH, nb_surch);
            // remplissage termine : REMPLISSAGE / NIVEAU BAS -> CHAUFFAGE / EAU CHAUDE
            if((aff == AFF_CHAUFFAGE || aff == AFF_EAU_CHAUDE)
               && (aff_prec == AFF_REMPLISSAGE || aff_prec == AFF_NIVEAU_BAS))
                nb_remp = Incrementer(ADR_REMPL, nb_remp);
        }

        // ---------- S5 : CONSULTATION DE L'HISTORIQUE (RB7) ----------
        if(flag_histo) {
            flag_histo = 0;
            if(etat != ETAT_URGENCE && etat != ETAT_SURCHAUFFE) {
                Lcd_Cmd(_LCD_CLEAR);
                Lcd_Out(1, 1, TXTE("CYCLES CHAUF:"));
                Lcd_Out(2, 1, TXTE("SUR:    REMP:"));
                for(k = 0; k < 3; k++) {
                    v_hist = Lire(k);
                    Lcd_Chr(H_LIG[k], H_COL[k], (char)(v_hist / 100) + '0');
                    Lcd_Chr_CP((char)((v_hist / 10) % 10) + '0');
                    Lcd_Chr_CP((char)(v_hist % 10) + '0');
                }
                for(i = 0; i < 30; i++) {
                    if(flag_urgence) break;
                    Delay_ms(100);
                }
                aff_prec = 0xFF;
            }
        }

        // ---------- AFFICHAGE LCD ----------
        if(aff != aff_prec) {
            Lcd_Cmd(_LCD_CLEAR);
            if(aff == AFF_REPOS) {
                Lcd_Out(1, 1, TXTE("SMART BOILER"));
                Lcd_Out(2, 1, TXTE("SYST. EN ATTENTE"));
            }
            else if(aff == AFF_REMPLISSAGE) {
                Lcd_Out(1, 1, TXTE("NIVEAU FAIBLE!"));
                Lcd_Out(2, 1, TXTE("REMPLISSAGE..."));
            }
            else if(aff == AFF_NIVEAU_BAS) {
                Lcd_Out(1, 1, TXTE("NIVEAU FAIBLE!"));
                Lcd_Out(2, 1, TXTE("CHAUFFAGE OFF"));
            }
            else if(aff == AFF_CHAUFFAGE) {
                Lcd_Out(1, 1, TXTE("CHAUFFAGE ACTIF"));
                Lcd_Out(2, 1, TXTE("TEMP : "));
            }
            else if(aff == AFF_EAU_CHAUDE) {
                Lcd_Out(1, 1, TXTE("EAU CHAUDE OK"));
                Lcd_Out(2, 1, TXTE("TEMP : "));
            }
            else if(aff == AFF_SURCHAUFFE) {
                Lcd_Out(1, 1, TXTE("SURCHAUFFE!!!"));
                Lcd_Out(2, 1, TXTE("CHAUFFAGE OFF"));
            }
            else {
                Lcd_Out(1, 1, TXTE("ARRET URGENCE!"));
                Lcd_Out(2, 1, TXTE("SYSTEME BLOQUE"));
            }
            aff_prec = aff;
        }

        // Mise a jour de la temperature a chaque cycle
        if(aff == AFF_CHAUFFAGE || aff == AFF_EAU_CHAUDE) {
            WordToStr(temp, txt);
            Lcd_Out(2, 8, txt);
            Lcd_Chr(2, 14, 'C');
        }

        // ---------- ATTENTE 500 ms, interrompue des qu'un bouton est appuye ----------
        for(i = 0; i < 50; i++) {
            if(flag_urgence || flag_start || flag_stop || flag_reset || flag_t0 || flag_histo)
                break;
            Delay_ms(10);

            // NOUVEAU : compte a rebours de la LED compteur (sans bloquer le programme)
            if(duree_led > 0) {
                duree_led--;
                if(duree_led == 0)
                    LED_COMPTEUR = !LED_COMPTEUR;
            }
        }
    }   // fin du while(1)
}