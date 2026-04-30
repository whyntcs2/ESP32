#include <WiFi.h>
#include <DHT.h>


const char* ssid = "Open WorkShop 2.4GHz"; // wifi
const char* password = "0000*0000";   //password


#define DHTPIN 26
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);


#define LED_PIN 23
String ledState = "OFF";


WiFiServer server(80);
String header;


unsigned long currentTime = millis();
unsigned long previousTime = 0;
const long timeoutTime = 2000;

void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);  

  
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected.");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

void loop() {
  WiFiClient client = server.available();   

  if (client) {
    currentTime = millis();
    previousTime = currentTime;
    Serial.println("New Client.");
    String currentLine = "";

    while (client.connected() && currentTime - previousTime <= timeoutTime) {
      currentTime = millis();
      if (client.available()) {
        char c = client.read();
        Serial.write(c);
        header += c;

        if (c == '\n') {
          if (currentLine.length() == 0) {

            if (header.indexOf("GET /23/on") >= 0) {
              Serial.println("GPIO 23 ON");
              ledState = "ON";
              digitalWrite(LED_PIN, HIGH);
            } else if (header.indexOf("GET /23/off") >= 0) {
              Serial.println("GPIO 23 OFF");
              ledState = "OFF";
              digitalWrite(LED_PIN, LOW);
            }

 
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println("Connection: close");
            client.println();

          
            float h = dht.readHumidity();
            float t = dht.readTemperature();

        
            client.println("<!DOCTYPE html><html>");
            client.println("<head><meta charset=\"UTF-8\">");
            client.println("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
            client.println("<style>body { font-family: Helvetica; text-align: center; }");
            client.println("h1 { color: #333; } p { font-size: 1.2em; }</style></head>");
            client.println("<body>");
            client.println("<h1>ESP32 DHT11 Web Server</h1>");

            if (isnan(h) || isnan(t)) {
              client.println("<p><strong>Error reading from DHT11 sensor!</strong></p>");
            } else {
              client.println("<p>Temperature: " + String(t) + " &deg;C</p>");
              client.println("<p>Humidity: " + String(h) + " %</p>");
            }

         
            client.println("<p>LED GPIO23 - State: " + ledState + "</p>");
            if (ledState == "OFF") {
              client.println("<p><a href=\"/23/on\"><button>BẬT LED</button></a></p>");
            } else {
              client.println("<p><a href=\"/23/off\"><button>TẮT LED</button></a></p>");
            }

            client.println("</body></html>");
            client.println();

            break;  
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;
        }
      }
    }
    header = "";       
    client.stop();     
    Serial.println("Client disconnected.\n");
  }
}
