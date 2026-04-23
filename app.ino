/* CP2: AICSS + Cyber - UrbanGreen */

#include <DHT.h>
#include "mbedtls/sha256.h"

// CP AICSS: Controle do LED
#define PINO_LED 26
bool acendeLED = false;

// CP AICSS: Controle do BOTAO
#define PINO_BOTAO 13

// CP AICSS: Controle do DHT22
#define PINO_DHT 19
#define MODELO_DHT DHT22
DHT dht(PINO_DHT, MODELO_DHT);

// Intervalo de coleta (DHT22 exige no minimo 2 segundos)
const int intervalo_coleta = 2000;
uint32_t tempo_anterior = 0;

// CP AICSS: Hashes SHA-256 das senhas (nunca em texto puro)
const char* senha_ativar   = "4edb013ddd533835f9418f626235340baf84e54547b7de252c2bbd5b19154db6";
const char* senha_desativar = "f31249626f94a7392c88c412f1a4ff85983f8cb7e33c986d3977d406d12ea85d";

// CP AICSS: Identificacao da estufa e controle de modo
int id_medicao = 1;
String nome_estufa = "ESTUFA_2";
bool modoAtivo = false;

// CP AICSS: FORNECIDO PELO PROFESSOR
String bytesToHex(const uint8_t* hash, size_t len);
String sha256(String entrada);

// CP AICSS: FORNECIDO PELO PROFESSOR
String comando = "";

void setup() {
    // CP AICSS: Inicializacao do Monitor Serial
    Serial.begin(115200);
    // CP AICSS: Inicializacao do pino do LED
    pinMode(PINO_LED, OUTPUT);
    // CP AICSS: Inicializacao do pino do BOTAO
    pinMode(PINO_BOTAO, INPUT_PULLUP);
    // CP AICSS: Inicializacao do sensor DHT22
    dht.begin();
    Serial.println("Sistema Inicializado - CP2 - AICSS + Cyber");
}

void loop() {
    // CP AICSS: FORNECIDO PELO PROFESSOR
    bool digitarSenha = false;

    // CP AICSS: Verifica se o botao foi pressionado
    if (digitalRead(PINO_BOTAO) == LOW) {
        digitarSenha = true;
        delay(300);
    }

    // CP AICSS: Verifica se a variavel digitarSenha eh verdadeira
    if (digitarSenha == true) {
        Serial.println("Digite a senha: ");

        // Espera o primeiro caractere chegar
        while (Serial.available() == 0) {
            delay(200);
        }

        Serial.setTimeout(1500);
        String pass = Serial.readStringUntil('\n');
        pass.trim();

        String hashDigitado = sha256(pass);
        Serial.print("Hash da senha digitada: ");
        Serial.println(hashDigitado);

        if (hashDigitado.equalsIgnoreCase(senha_ativar)) {
            modoAtivo = true;
            // CP AICSS: Aviso de senha de ATIVACAO correta
            Serial.println(">> Senha de ATIVACAO aceita. Iniciando coleta da estufa.");
            // CP AICSS: Cabecalho do .csv
            Serial.println("id,estufa,temperatura,umidade,indice_calor,hash");
            // CP AICSS: Acende o LED
            digitalWrite(PINO_LED, HIGH);
            acendeLED = true;
        } else if (hashDigitado.equalsIgnoreCase(senha_desativar)) {
            modoAtivo = false;
            // CP AICSS: Aviso de senha de DESATIVACAO correta
            Serial.println(">> Senha de DESATIVACAO aceita. Coleta encerrada.");
            // CP AICSS: Desliga o LED
            digitalWrite(PINO_LED, LOW);
            acendeLED = false;
        } else {
            // CP AICSS: Senha incorreta
            Serial.println(">> Senha invalida! Acesso negado.");
        }
        digitarSenha = false;
    }

    if (modoAtivo) {
        if (millis() - tempo_anterior >= intervalo_coleta) {
            tempo_anterior = millis();

            // Coleta da temperatura
            float temperatura = dht.readTemperature();

            // Coleta da umidade
            float umidade = dht.readHumidity();

            // Verifica se a medicao eh invalida
            if (isnan(temperatura) || isnan(umidade)) {
                Serial.println("ERRO: falha na leitura do sensor DHT22!");
                return;
            }

            // Coleta do indice de calor
            float indice_calor = dht.computeHeatIndex(temperatura, umidade, false);

            // Imprime os valores no formato CSV + hash
            String linha = String(id_medicao) + "," + nome_estufa + "," +
                           String(temperatura) + "," + String(umidade) + "," +
                           String(indice_calor);
            String hashLinha = sha256(linha);

            Serial.print(linha);
            Serial.print(",");
            Serial.println(hashLinha);

            id_medicao++;
        }
    }
    delay(50);
}

/* FUNCOES FORNECIDAS PELO PROFESSOR PARA USO DE SHA-256 EM ESP32 */

// Funcao para converter bytes para string hexadecimal
String bytesToHex(const uint8_t* hash, size_t len) {
    String hex = "";
    const char hexChars[] = "0123456789abcdef";
    for (size_t i = 0; i < len; i++) {
        hex += hexChars[(hash[i] >> 4) & 0x0F];
        hex += hexChars[hash[i] & 0x0F];
    }
    return hex;
}

// Funcao para calcular SHA-256 de uma string
String sha256(String entrada) {
    uint8_t hash[32];
    mbedtls_sha256_context ctx;

    mbedtls_sha256_init(&ctx);
    mbedtls_sha256_starts_ret(&ctx, 0);
    mbedtls_sha256_update_ret(&ctx, (const unsigned char*)entrada.c_str(), entrada.length());
    mbedtls_sha256_finish_ret(&ctx, hash);
    mbedtls_sha256_free(&ctx);

    return bytesToHex(hash, sizeof(hash));
}
