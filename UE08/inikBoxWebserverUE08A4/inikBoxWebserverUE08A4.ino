/*
  IniK-Box - Messwerte auf dem Display und auf einer eigenen Webseite
  Informatik im Kontext, WiSe 26/27

  Hardware: Carenuity C3 Mini auf der Platine IniK-Box v1.3
  In der Arduino IDE als Board "LOLIN C3 MINI" auswaehlen.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 8      SDA (I2C) - Sensor und Display
  GPIO 10     SCL (I2C) - Sensor und Display

  Bauteile am I2C-Bus und ihre Adressen
  BMP280   0x76   Luftdruck und Temperatur
  AHT20    0x38   Luftfeuchte und Temperatur
  Display  0x3C   OLED, 64 x 48 Pixel

  Benoetigte Bibliotheken (Bibliotheksverwalter der Arduino IDE):
  U8g2, Adafruit AHTX0, Adafruit BMP280 Library
  WiFi und WebServer gehoeren zum ESP32-Boardpaket und muessen nicht
  installiert werden.

  WLAN-Name und Passwort stehen in der Datei zugangsdaten.h, nicht hier.
  Trag dort dein WLAN ein. Damit die Datei nicht in dein Repository kommt,
  traegst du zugangsdaten.h in die Datei .gitignore deines Repositorys ein.

  Aufbau nach dem EVA-Prinzip:
  messen()          Eingabe      - Werte vom Sensor holen
  zeigeAufDisplay() Ausgabe 1    - Werte auf das Display
  sendeSeite()      Ausgabe 2    - Werte als Webseite an den Browser

  Vorgegeben ist nur die Temperatur. Luftfeuchte und Luftdruck ergaenzt
  du selbst - an den drei Stellen, die mit AUFGABE markiert sind.

  Fuer die Zusatzaufgabe (Warnung per Blinken): Die RGB-LED sitzt an
  GPIO 7 und wird mit der Bibliothek Adafruit NeoPixel angesteuert -
  wie im Sketch inikBoxBlinkTaster aus Uebungszettel 05.
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte
float druck      = 0;        // Hektopascal

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;   // alle 2 Sekunden messen

const int TASTER_SCHWARZ = 5;   // weiter
const int TASTER_ROT     = 4;   // zurueck

int menuIndex   = 0;
int letzterIndex = -1;

String nachricht = "Noch keine Nachricht";

// ---------- Eingabe ----------
void messen() {
  temperatur = bmp.readTemperature();
  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;
  druck = bmp.readPressure() / 100.0;
}

// ---------- Ausgabe 1: Display ----------
void zeigeAufDisplay() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  
  if (menuIndex == 0) {
    display.setCursor(0, 10);
    display.print("Temperatur:");

    display.setCursor(0, 21);
    display.print(temperatur, 1);
    display.print(" C");
  }

  if (menuIndex == 1) {
    display.setCursor(0, 10);
    display.print("Feuchte:");

    display.setCursor(0, 21);
    display.print(feuchte, 1);
    display.print(" %");
  }

  if (menuIndex == 2) {
    display.setCursor(0, 10);
    display.print("Luftdruck:");

    display.setCursor(0, 21);
    display.print(druck, 1);
    display.print(" hPa");
  }

  if (menuIndex == 3) {
    display.setCursor(0, 10);
    display.print(nachricht.substring(0, 10));
    
    display.setCursor(0, 22);
    display.print(nachricht.substring(10, 20));
    
    display.setCursor(0, 34);
    display.print(nachricht.substring(20, 30));
    
    display.setCursor(0, 46);
    display.print(nachricht.substring(30, 40));
  }

  if (menuIndex != 3){
    display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
    display.setCursor(0, 46);
    display.print(WiFi.softAPIP());
    
  }
  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite ----------
// Wird jedes Mal aufgerufen, wenn ein Browser die Adresse der Box oeffnet.
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  //Nachrichtenformular
  seite += "<form action='/nachricht' method='post'><input name='text'maxlength='40'><button>Senden</button></form>";
  seite += "<p>Nachricht: " + nachricht + "</p>";
  //Messdaten
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Luftfeuchtigkeit: " + String(feuchte, 1) + " %</p>";
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";
  //Seiten auf der Box wechseln
  seite += "<p><a href='/weiter'>Weiter zur nächsten Seite</a></p>";
  seite += "<p><a href='/start'>Zurück zum Anfang</a></p>";
  seite += "<p><a href='/ueber'>Über diese Box</a></p>";
  seite += "</body></html>";

  server.send(200, "text/html", seite);
}

void sendeUeber() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>Über diese Box</title></head><body>";

  seite += R"(
    <h1>Über diese Box</h1>

    <h2>Steckbrief</h2>

    <p>
    Eine unzureichende Regulierung der Temperatur und Luftfeuchtigkeit 
    im Gewächshaus kann das Wachstum von Obst und Gemüse beeinträchtigen.
    Die Box würde Gärtnern und Menschen, die im eigenen Garten Obst und 
    Gemüse anbauen, dabei helfen, die Umgebungsbedingungen zu kontrollieren. 
    Außerdem benachrichtigt sie den Nutzer bei kritischen Messwerten, 
    beispielsweise wenn die Luftfeuchtigkeit zu hoch ist und das Fenster geöffnet werden muss.
    Im Vergleich zu einer Wetterstation aus dem Kaufhaus ist die Box 
    kostengünstiger und kann ganz nach persönlichen Bedürfnissen programmiert werden.
    </p>

    <h2>Ziele</h2>
    <ul>
      <li>Temperatur und Luftfeuchtigkeit anzeigen
      <li>Eine Warnung aussenden, wenn die Messwerte außerhalb der Grenzwerte liegen
      <li>Den Verlauf der Messwerte aufzeichnen und anzeigen
    </ul>

    <p><a href="/">Zurück zur Startseite</a></p>
    )";
    
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}
  
void nimmNachricht() {
  nachricht = server.arg("text");
  menuIndex = 3;

  server.sendHeader("Location", "/");
  server.send(303);
}

void weiter() {
  menuIndex = (menuIndex + 1) % 4;
  server.sendHeader("Location", "/");
  server.send(303);
}

void start() {
  menuIndex = 0;
  server.sendHeader("Location", "/");
  server.send(303);
}

void setup() {
  Serial.begin(115200);
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);
  Wire.begin(8, 10);

  display.begin();
  display.enableUTF8Print();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x77)");

  // ---------- ins WLAN ----------
  WiFi.mode(WIFI_AP);
  WiFi.softAP("IniK-Box-Angelika", "merrychristmas");

  display.setFont(u8g2_font_4x6_tf);
  display.setCursor(0, 46);
  
  Serial.print("Adresse: http://");
  Serial.println(WiFi.softAPIP());

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);   // Adresse "/" -> Funktion sendeSeite
  server.on("/ueber", sendeUeber);
  server.on("/weiter", weiter);
  server.on("/start", start);
  server.on("/nachricht", HTTP_POST, nimmNachricht);

  server.begin();

  messen();
  zeigeAufDisplay();
}

void loop() {
  server.handleClient();  // Hat ein Browser angefragt? Dann antworten.

  if (digitalRead(TASTER_SCHWARZ) == LOW) { //nächste Seite
    menuIndex = (menuIndex + 1) % 4;
    delay(200);
  }
  if (digitalRead(TASTER_ROT) == LOW) { // zurück zur ersten Seite
    menuIndex = (menuIndex + 3) % 4;
    delay(200);
  }
  if (menuIndex != letzterIndex) {
    zeigeAufDisplay();
    letzterIndex = menuIndex;
  }

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeAufDisplay();
  }
}
