#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h> // Adicionada para tratar JSON

// --- Configurações do Wi-Fi ---
const char* SSID = "mario";
const char* SENHA_WIFI = "!senai1234";

// --- Configurações do MQTT ---
const char* BROKER_MQTT = "broker.hivemq.com"; // Usando um broker público para teste
const int PORTA_MQTT = 1883;
const char* TOPICO_SUBSCRIBE = "led/ligar"; // Tópico para receber comandos
const char* ID_MQTT = "esp8266-cliente-12345";     // ID único para o cliente

// --- Pinos dos LEDs ---
#define LED_STATUS_PIN D1 // LED que indica conexão (GPIO5)
#define LED_CONTROLE_PIN D2 // LED controlado pelo MQTT (GPIO4)

// --- Variáveis Globais ---
WiFiClient espClient;
PubSubClient client(espClient);
long lastMsg = 0;

// --- Protótipos das Funções ---
void setup_wifi();
void callback(char* topic, byte* payload, unsigned int length);
void reconectar();

void setup() {
  // Inicia a comunicação serial para debug
  Serial.begin(115200);

  // Configura os pinos dos LEDs como saída
  pinMode(LED_STATUS_PIN, OUTPUT);
  pinMode(LED_CONTROLE_PIN, OUTPUT);
  digitalWrite(LED_STATUS_PIN, LOW); // Mantém o LED de status desligado inicialmente
  digitalWrite(LED_CONTROLE_PIN, LOW); // E o de controle também

  setup_wifi(); // Conecta ao Wi-Fi

  // Configura o cliente MQTT
  client.setServer(BROKER_MQTT, PORTA_MQTT);
  client.setCallback(callback); // Define a função que será chamada ao receber mensagens
}

void loop() {
  // Se não estiver conectado ao MQTT, tenta reconectar
  if (!client.connected()) {
    reconectar();
  }
  // Permite que o cliente processe mensagens recebidas e mantenha a conexão
  client.loop();
}

/**
 * @brief Conecta à rede Wi-Fi.
 */
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando a ");
  Serial.println(SSID);

  WiFi.mode(WIFI_STA); // Define o modo Station
  WiFi.begin(SSID, SENHA_WIFI);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi conectado!");
  Serial.print("Endereço de IP: ");
  Serial.println(WiFi.localIP());
}

/**
 * @brief Função chamada quando uma mensagem é recebida no tópico assinado.
 */
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Mensagem recebida no tópico: ");
  Serial.println(topic);

  // Converte o payload para uma String para facilitar a manipulação
  String mensagem = "";
  for (int i = 0; i < length; i++) {
    mensagem += (char)payload[i];
  }
  StaticJsonDocument<200> doc;
  DeserializationError erro = deserializeJson(doc, mensagem);
  if (erro)
  {
    Serial.print("Erro ao parsear JSON: ");
    Serial.println(erro.c_str());
    return;
  }
  Serial.print("Mensagem: ");
  Serial.println(mensagem);
  Serial.print("Comando extraído do JSON: ");
  String comando = doc["comando"];
  Serial.println(comando);

  // Se o tópico for o correto, controla o LED
  if (String(topic) == TOPICO_SUBSCRIBE) {
    if (comando == "LIGA") {
      digitalWrite(LED_CONTROLE_PIN, HIGH); // Liga o LED
      Serial.println("LED de controle LIGADO");
    } else if (comando == "DESLIGA") {
      digitalWrite(LED_CONTROLE_PIN, LOW); // Desliga o LED
      Serial.println("LED de controle DESLIGADO");
    }
  }
}

/**
 * @brief Tenta se (re)conectar ao broker MQTT.
 */
void reconectar() {
  // Loop até que estejamos conectados
  while (!client.connected()) {
    Serial.print("Tentando conectar ao MQTT...");
    // Tenta conectar
    if (client.connect(ID_MQTT)) {
      Serial.println("Conectado!");
      // Assina (se inscreve) o tópico para receber mensagens
      client.subscribe(TOPICO_SUBSCRIBE);
      // Acende o LED de status para indicar que tudo está conectado
      digitalWrite(LED_STATUS_PIN, HIGH);
    } else {
      Serial.print("falhou, rc=");
      Serial.print(client.state());
      Serial.println(" tentando novamente em 5 segundos");
      // Desliga o LED de status se a conexão falhar
      digitalWrite(LED_STATUS_PIN, LOW);
      // Espera 5 segundos antes de tentar novamente
      delay(5000);
    }
  }
}