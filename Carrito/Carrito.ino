#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <WiFi.h>
#include <WiFiUdp.h>

//--------------------------------------------------
// Red Wi-Fi del carro
//--------------------------------------------------

const char* WIFI_SSID = "CARRO";
const char* WIFI_PASSWORD = "Carro923";

const uint16_t UDP_PORT = 4210;

IPAddress localIP(192, 168, 4, 1);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

WiFiUDP udp;

Servo direccion;
Adafruit_ADXL345_Unified accel =
    Adafruit_ADXL345_Unified(12345);

bool acelerometroDisponible = false;

float anguloX = 0.0f;

const float PENDIENTE_UMBRAL = 30.0f;

const uint8_t PWM_PENDIENTE = 200;

bool asistentePendiente = true;

const unsigned long INTERVALO_ACELEROMETRO_MS = 20;

unsigned long ultimaLecturaAcelerometroMs = 0;

//--------------------------------------------------
// Pines
//--------------------------------------------------

const int SERVO_PIN = 23;

const int ENA = 15;
const int IN1 = 2;
const int IN2 = 4;

const int ENB = 5;
const int IN3 = 16;
const int IN4 = 17;

//--------------------------------------------------
// Configuración del control
//--------------------------------------------------

// Ajustar según la fuerza mínima necesaria para mover el carro
const uint8_t PWM_RALENTI = 160;

// Pedal mayor a estos valores se considera presionado
const uint8_t UMBRAL_EMBRAGUE = 100;
const uint8_t UMBRAL_FRENO = 20;
const uint8_t ZONA_MUERTA_ACELERADOR = 8;

// Límites de velocidad de cada marcha:
//
// Índice 0 = neutro
// Índice 1 = primera
// Índice 2 = segunda
// Índice 3 = tercera
// Índice 4 = reversa

const uint8_t LIMITE_MARCHA[5] =
{
    0,      // Neutro
    200,     // Primera
    220,    // Segunda
    255,    // Tercera
    230     // Reversa
};

const float FACTOR_FUERZA_MARCHA[5] =
{
    0.0f,   // Neutro
    0.55f,   // Primera
    0.75f,  // Segunda
    1.00f,  // Tercera
    0.85f   // Reversa
}; 

//--------------------------------------------------
// Protocolo serial
//--------------------------------------------------

const uint8_t HEADER = 0xAA;
const uint8_t PACKET_SIZE = 8;

uint8_t packet[PACKET_SIZE];
uint8_t packetIndex = 0;

//--------------------------------------------------
// Estado del vehículo
//--------------------------------------------------

uint8_t marchaActiva = 0;
bool motorEncendido = false;
uint8_t ultimoServo = 255;

bool direccionReversa = false;
bool direccionConfigurada = false;

//--------------------------------------------------
// Seguridad por pérdida de comunicación
//--------------------------------------------------

const unsigned long TIMEOUT_COMANDO_MS = 250;

unsigned long ultimoPaqueteMs = 0;

void iniciarWiFi()
{
    WiFi.mode(WIFI_AP);

    WiFi.softAPConfig(
        localIP,
        gateway,
        subnet);

    WiFi.softAP(
        WIFI_SSID,
        WIFI_PASSWORD);

    // Desactiva el ahorro de energía para mejorar
    // la respuesta durante el control.
    WiFi.setSleep(false);

    udp.begin(UDP_PORT);
}
//--------------------------------------------------
// Motores
//--------------------------------------------------

void detenerMotores()
{
    ledcWrite(ENA, 0);
    ledcWrite(ENB, 0);
}

void configurarDireccion(bool reversa)
{
    if (direccionConfigurada && direccionReversa == reversa)
        return;

    // Siempre retirar potencia antes de invertir
    detenerMotores();

    if (reversa)
    {
        digitalWrite(IN1, HIGH);
        digitalWrite(IN2, LOW);

        digitalWrite(IN3, HIGH);
        digitalWrite(IN4, LOW);
    }
    else
    {
        digitalWrite(IN1, LOW);
        digitalWrite(IN2, HIGH);

        digitalWrite(IN3, LOW);
        digitalWrite(IN4, HIGH);
    }

    direccionReversa = reversa;
    direccionConfigurada = true;
}

//--------------------------------------------------
// Cambio de marcha
//--------------------------------------------------

void procesarCambioMarcha(
    uint8_t marchaSolicitada,
    bool embraguePresionado)
{
    if (marchaSolicitada > 4)
        return;

    // Sin embrague no se permite cambiar
    if (!embraguePresionado)
        return;

    if (marchaSolicitada == marchaActiva)
        return;

    marchaActiva = marchaSolicitada;

    if (marchaActiva == 4)
    {
        configurarDireccion(true);
    }
    else if (marchaActiva >= 1 && marchaActiva <= 3)
    {
        configurarDireccion(false);
    }
}

//--------------------------------------------------
// Calcular potencia del motor
//--------------------------------------------------

uint8_t calcularPWM(
    uint8_t throttle,
    uint8_t brake,
    uint8_t clutch)
{

    if(!motorEncendido)
    {
        return 0;
    }



    const bool frenoPresionado =
        brake >= UMBRAL_FRENO;



    if(frenoPresionado)
        return 0;



    if(marchaActiva == 0)
        return 0;




    const uint8_t limite =
        LIMITE_MARCHA[marchaActiva];



    //----------------------------------
    // EMBRAGUE PROGRESIVO
    //----------------------------------

    float factorEmbrague =
        1.0f -
        (clutch / 255.0f);



    /*
       clutch 255 = totalmente pisado
       clutch 0   = totalmente soltado
    */



    if(factorEmbrague < 0.05f)
    {
        return 0;
    }



    // Zona de fricción

    factorEmbrague =
        constrain(
            factorEmbrague,
            0.0f,
            1.0f);




    //----------------------------------
    // ACELERADOR
    //----------------------------------

    long pwm;

    if(throttle <= ZONA_MUERTA_ACELERADOR)
    {
        // fuerza mínima del motor en ralentí

        pwm = PWM_RALENTI + 25;
    }
    else
    {
        pwm =
            map(
                throttle,
                ZONA_MUERTA_ACELERADOR,
                255,
                PWM_RALENTI + 25,
                limite);
    }
    // Fuerza según marcha

    pwm =
        pwm *
        FACTOR_FUERZA_MARCHA[marchaActiva];


    // Efecto embrague

    pwm =
        pwm *
        factorEmbrague;



    //----------------------------------
    // Mínimo para vencer fricción
    //----------------------------------

    if(pwm > 0 &&
       pwm < 80)
    {
        pwm = 80;
    }

    pwm =
        constrain(
            pwm,
            0,
            limite);

    // Si intenta salir en una marcha alta
    // sin suficiente acelerador

    if(marchaActiva == 2 &&
        throttle < 50)
    {
        pwm *= 0.75;
    }

    if(marchaActiva == 3 &&
        throttle < 80)
    {
        pwm *= 0.60;
    }
    return (uint8_t)pwm;

}

//--------------------------------------------------
// Aplicar comando recibido
//--------------------------------------------------
uint8_t ultimoThrottle = 0;
uint8_t ultimoBrake = 0;
uint8_t ultimoClutch = 0;

void aplicarComando(
    uint8_t servo,
    uint8_t throttle,
    uint8_t brake,
    uint8_t clutch,
    uint8_t gear,
    uint8_t ignition)
{
    ultimoThrottle = throttle;
    ultimoBrake = brake;
    motorEncendido =
    ignition == 1;
    ultimoClutch = clutch;
    //--------------------------------------------------
    // Dirección del servo
    //--------------------------------------------------

    servo = constrain(servo, 70, 130);

    if (servo != ultimoServo)
    {
        direccion.write(servo);
        ultimoServo = servo;
    }

    //--------------------------------------------------
    // Embrague
    //--------------------------------------------------

    const bool embraguePresionado =
        clutch >= UMBRAL_EMBRAGUE;

    //--------------------------------------------------
    // Cambio de marcha
    //--------------------------------------------------

    procesarCambioMarcha(
        gear,
        embraguePresionado);

    //--------------------------------------------------
    // Potencia del motor
    //--------------------------------------------------

    const uint8_t pwmMotor =
        calcularPWM(
            throttle,
            brake,
            clutch);

    if (anguloX < PENDIENTE_UMBRAL && marchaActiva == 0){
        Serial.println("si");
        detenerMotores();
    }
    else{
        ledcWrite(ENA, pwmMotor);
        ledcWrite(ENB, pwmMotor);
    }
    
}

void leerComandosWiFi()
{
    int packetSize = udp.parsePacket();

    while (packetSize > 0)
    {
        if (packetSize == PACKET_SIZE)
        {
            const int bytesRead =
                udp.read(
                    packet,
                    PACKET_SIZE);

            if (
                bytesRead == PACKET_SIZE &&
                packet[0] == HEADER)
            {
                const uint8_t checksumCalculado =
                    packet[1] ^
                    packet[2] ^
                    packet[3] ^
                    packet[4] ^
                    packet[5] ^
                    packet[6];

                const uint8_t checksumRecibido =
                    packet[7];

                if (checksumCalculado ==checksumRecibido)
                {
                    aplicarComando(
                        packet[1], // Servo
                        packet[2], // Acelerador
                        packet[3], // Freno
                        packet[4], // Embrague
                        packet[5],  // Marcha
                        packet[6]  // Ignition
                    );

                    ultimoPaqueteMs = millis();
                }
            }
        }
        else
        {
            // Descartar paquetes con tamaño incorrecto
            while (udp.available() > 0)
            {
                udp.read();
            }
        }

        packetSize = udp.parsePacket();
    }
}

void iniciarAcelerometro()
{
    // SDA = GPIO 21
    // SCL = GPIO 22
    Wire.begin(21, 22);

    acelerometroDisponible = accel.begin();

    if (acelerometroDisponible)
    {
        accel.setRange(ADXL345_RANGE_16_G);
        accel.setDataRate(ADXL345_DATARATE_100_HZ);
    }
}

void leerInclinacionX()
{
    if (!acelerometroDisponible)
        return;

    const unsigned long ahora = millis();

    if (ahora - ultimaLecturaAcelerometroMs <
        INTERVALO_ACELEROMETRO_MS)
    {
        return;
    }

    ultimaLecturaAcelerometroMs = ahora;

    sensors_event_t event;

    accel.getEvent(&event);

    const float x = event.acceleration.x;
    const float y = event.acceleration.y;
    const float z = event.acceleration.z;

    anguloX =
        atan2f(
            y,
            sqrtf((x * x) + (z * z))
        ) *
        180.0f /
        PI;

    Serial.print("Inclinacion x:");
    Serial.println(anguloX);
}

//--------------------------------------------------
// Control por inclinación
//--------------------------------------------------

void aplicarPendiente(
    uint8_t throttle,
    uint8_t brake,
    uint8_t clutchActual)
{
    //---------------------------------
    // 1. Freno siempre gana
    //---------------------------------

    if(brake >= UMBRAL_FRENO)
    {
        detenerMotores();
        return;
    }

    //---------------------------------
    // Vehículo libre por embrague
    //---------------------------------

    if(clutchActual > 240)
    {
        if(anguloX > PENDIENTE_UMBRAL)
        {
            // pendiente hacia atrás

            configurarDireccion(true);

            ledcWrite(ENA, PWM_PENDIENTE);
            ledcWrite(ENB, PWM_PENDIENTE);

            return;
        }


        if(anguloX < -PENDIENTE_UMBRAL)
        {
            // pendiente hacia adelante

            configurarDireccion(false);

            ledcWrite(ENA, PWM_PENDIENTE);
            ledcWrite(ENB, PWM_PENDIENTE);

            return;
        }

        detenerMotores();
        return;
    }

    //---------------------------------
// Acelerador siempre gana
//---------------------------------

    if(
        throttle > ZONA_MUERTA_ACELERADOR
    )
    {

        // Avance hacia adelante

        configurarDireccion(false);


        uint8_t pwm =
            map(
                throttle,
                ZONA_MUERTA_ACELERADOR,
                255,
                80,
                220
            );


        ledcWrite(
            ENA,
            pwm);

        ledcWrite(
            ENB,
            pwm);


        return;
    }
    //---------------------------------
    // Neutro encendido:
    // solo permite pendiente positiva
    //---------------------------------

    if(
        marchaActiva == 0
    )
    {

        if(anguloX > PENDIENTE_UMBRAL)
        {

            configurarDireccion(true);

            ledcWrite(
                ENA,
                PWM_PENDIENTE);

            ledcWrite(
                ENB,
                PWM_PENDIENTE);

        }
        else if(anguloX < -PENDIENTE_UMBRAL){
            configurarDireccion(false);

            ledcWrite(
                ENA,
                PWM_PENDIENTE);

            ledcWrite(
                ENB,
                PWM_PENDIENTE);
        }
        else
        {
            detenerMotores();
        }


        return;
    }

    //---------------------------------
    // 2. Pendiente en neutro
    // Carro encendido
    //---------------------------------

    if(
        anguloX > PENDIENTE_UMBRAL
    )
    {

        configurarDireccion(true);
        ledcWrite(
            ENA,
            PWM_PENDIENTE);
        ledcWrite(
            ENB,
            PWM_PENDIENTE);
        return;
    }


    //---------------------------------
    // 4. Acelerador gana
    //---------------------------------

    if(
        motorEncendido &&
        throttle > ZONA_MUERTA_ACELERADOR
    )
    {

        configurarDireccion(false);


        uint8_t pwm =
            map(
                throttle,
                ZONA_MUERTA_ACELERADOR,
                255,
                80,
                220);


        ledcWrite(ENA,pwm);
        ledcWrite(ENB,pwm);

        return;
    }



    //---------------------------------
    // 5. Pendiente normal
    //---------------------------------

    if(
        abs(anguloX) > PENDIENTE_UMBRAL
    )
    {

        if(anguloX > 0)
        {
            // Pendiente positiva:
            // marcha atrás

            configurarDireccion(true);
        }
        else
        {
            // Pendiente negativa:
            // hacia adelante

            configurarDireccion(false);
        }


        ledcWrite(
            ENA,
            PWM_PENDIENTE);

        ledcWrite(
            ENB,
            PWM_PENDIENTE);


        return;
    }



    if(anguloX < -PENDIENTE_UMBRAL)
    {

        configurarDireccion(false);
        ledcWrite(
            ENA,
            PWM_PENDIENTE);

        ledcWrite(
            ENB,
            PWM_PENDIENTE);

        return;
    }
    
}
//--------------------------------------------------
// Configuración
//--------------------------------------------------

void setup()
{
    // Se conserva solamente para depuración futura.
    // No se utiliza para controlar el carro.
    Serial.begin(115200);

    iniciarWiFi();

    iniciarAcelerometro();

    direccion.setPeriodHertz(50);
    direccion.attach(SERVO_PIN, 500, 2500);
    direccion.write(100);

    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);

    ledcAttach(ENA, 5000, 8);
    ledcAttach(ENB, 5000, 8);

    detenerMotores();
    configurarDireccion(false);

    ultimoPaqueteMs = millis();
}
//--------------------------------------------------
// Ciclo principal
//--------------------------------------------------

void loop()
{
    leerComandosWiFi();

    // Continúa leyendo la inclinación,
    // pero no la imprime.
    leerInclinacionX();
    aplicarPendiente(
        ultimoThrottle,
        ultimoBrake,
        ultimoClutch
    );
    //--------------------------------------------------
    // Seguridad por pérdida de conexión
    //--------------------------------------------------

    if (
        millis() - ultimoPaqueteMs >
        TIMEOUT_COMANDO_MS)
    {
        detenerMotores();

        // Obliga a colocar nuevamente una marcha
        // usando el embrague cuando regrese la conexión.
        marchaActiva = 0;
    }
}