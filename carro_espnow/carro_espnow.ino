#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>
//==================================================
// SELECCION DE SENSOR
//==================================================

// 1 = MPU6050
// 2 = ADXL345

#define TIPO_SENSOR 1
#include <Wire.h>
#include <Adafruit_Sensor.h>
#if TIPO_SENSOR == 2
    #include <Adafruit_ADXL345_U.h>
#endif

//==================================================
// IDENTIFICACION
//==================================================

const uint8_t MI_ID_VEHICULO = 1;

//==================================================
// PAQUETE ESP-NOW
// DEBE SER IGUAL AL MAESTRO
//==================================================

typedef struct{
uint8_t id_destino;
uint8_t servo;
uint8_t throttle;
uint8_t brake;
uint8_t clutch;
uint8_t gear;
uint8_t ignition;
uint8_t checksum;
}ControlPacket;

volatile ControlPacket comando;

//==================================================
// SERVO
//==================================================

Servo direccion;
const int SERVO_PIN = 23;
uint8_t ultimoServo = 255;
volatile bool nuevoServo = false;
volatile uint8_t servoPendiente = 100;
bool acelerometroDisponible = false;
bool direccionReversa = false;
bool direccionConfigurada = false;
// Pedal mayor a estos valores se considera presionado
const uint8_t UMBRAL_EMBRAGUE = 100;
const uint8_t UMBRAL_FRENO = 20;
const uint8_t ZONA_MUERTA_ACELERADOR = 8;
// Ajustar según la fuerza mínima necesaria para mover el carro
const uint8_t PWM_RALENTI = 160;
//==================================================
// PUENTE H
//==================================================

const int ENA = 18;
const int ENB = 19;

// MOTOR A
const int IN1 = 2;
const int IN2 = 4;

// MOTOR B
const int IN3 = 16;
const int IN4 = 17;

//==================================================
// VARIABLES
//==================================================

bool motorEncendido=false;
uint8_t marchaActiva=0;
const byte REVERSA = 6;
const byte marchareversa = 6 ;
unsigned long ultimoPaqueteMs=0;
const unsigned long TIMEOUT_MS=500;
const uint8_t LIMITE_MARCHA[7]={0,200,220,255,255,255,220};

const float FACTOR_FUERZA_MARCHA[7] ={
    0.00f,   // Neutro
    0.65f,   // Primera
    0.75f,  // Segunda
    1.00f,  // Tercera
    1.00f,  // Cuarta
    1.00f,  // Quinta
    0.85f   // Reversa
}; 

#if TIPO_SENSOR == 2
    Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);
#endif

#if TIPO_SENSOR == 1
    #define MPU6050_ADDR 0x68
#endif

bool asistentePendiente = true;
float anguloX = 0.0f;
const float PENDIENTE_UMBRAL = 15.0f;
const uint8_t PWM_PENDIENTE = 150;
const unsigned long INTERVALO_ACELEROMETRO_MS = 20;
unsigned long ultimaLecturaAcelerometroMs = 0;

//--------------------------------------------------
// Cambio de marcha
//--------------------------------------------------

void procesarCambioMarcha(uint8_t marchaSolicitada, bool embraguePresionado){
    if (marchaSolicitada > 6)
        return;
    // Sin embrague no se permite cambiar
    if (!embraguePresionado)
        return;
    if (marchaSolicitada == marchaActiva)
        return;
    marchaActiva = marchaSolicitada;
}

//--------------------------------------------------
// Calcular potencia del motor
//--------------------------------------------------

uint8_t calcularPWM(uint8_t throttle,uint8_t brake,uint8_t clutch){
    if(!motorEncendido){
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
    if(factorEmbrague < 0.05f){
        return 0;
    }

    // Zona de fricción
    factorEmbrague =constrain(factorEmbrague,0.0f,1.0f);
    //----------------------------------
    // ACELERADOR
    //----------------------------------
    long pwm;
    if(throttle <= ZONA_MUERTA_ACELERADOR){
        // fuerza mínima del motor en ralentí
        pwm = PWM_RALENTI + 25;
    }
    else{
        pwm =map(throttle,ZONA_MUERTA_ACELERADOR,255,PWM_RALENTI + 25, limite);
    }
    // Fuerza según marcha
    pwm = pwm * FACTOR_FUERZA_MARCHA[marchaActiva];
    // Efecto embrague
    pwm = pwm * factorEmbrague;
    //----------------------------------
    // Mínimo para vencer fricción
    //----------------------------------
    if(pwm > 0 && pwm < 80){
        pwm = 80;
    }
    pwm = constrain(pwm, 0, limite);
    // Si intenta salir en una marcha alta
    // sin suficiente acelerador
    if(marchaActiva == 2 &&throttle < 50){
        pwm *= 0.75;
    }
    if(marchaActiva == 3 && throttle < 80){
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

void aplicarComando(uint8_t servo, uint8_t throttle, uint8_t brake, uint8_t clutch, uint8_t gear, uint8_t ignition){
    ultimoThrottle = throttle;
    ultimoBrake = brake;
    motorEncendido =
    ignition == 1;
    ultimoClutch = clutch;
    //--------------------------------------------------
    // Dirección del servo
    //--------------------------------------------------
    servo = constrain(servo, 70, 130);
    if (servo != ultimoServo){
        direccion.write(servo);
        ultimoServo = servo;
    }

    //--------------------------------------------------
    // Embrague
    //--------------------------------------------------

    const bool embraguePresionado = clutch >= UMBRAL_EMBRAGUE;

    //--------------------------------------------------
    // Cambio de marcha
    //--------------------------------------------------

    procesarCambioMarcha(gear, embraguePresionado);

    //--------------------------------------------------
    // Potencia del motor
    //--------------------------------------------------

    const uint8_t pwmMotor = calcularPWM(throttle, brake, clutch);
    if (anguloX < PENDIENTE_UMBRAL && marchaActiva == 0){
        detenerMotores();
    }
    else{
        if(marchaActiva == marchareversa){
            // REVERSA
            configurarDireccion(true,pwmMotor);
        }
        else{
            // ADELANTE
            configurarDireccion(false,pwmMotor);
        }
    } 
}

//==================================================
// DETENER MOTOR
//==================================================

void detenerMotores(){
    ledcWrite(IN1,0);
    ledcWrite(IN2,0);
    ledcWrite(IN3,0);
    ledcWrite(IN4,0);
}

//==================================================
// MOVER MOTOR
//==================================================

void moverMotor(bool reversa,uint8_t pwm){
    if(reversa){
        ledcWrite(IN1,pwm);
        ledcWrite(IN2,0);
        ledcWrite(IN3,pwm);
        ledcWrite(IN4,0);
    }
    else{
        ledcWrite(IN1,0);
        ledcWrite(IN2,pwm);
        ledcWrite(IN3,0);
        ledcWrite(IN4,pwm);
    }
}
//==================================================
// CAMBIO MARCHA
//==================================================

void cambiarMarcha(uint8_t nueva,bool embrague){
    if(nueva > 6)
        return;
    marchaActiva = nueva;
}

//==================================================
// CALCULAR PWM
//==================================================

uint8_t calcularPWM(){
    if(!motorEncendido)
        return 0;

    if(marchaActiva==0)
        return 0;

    if(comando.brake > UMBRAL_FRENO)
        return 0;

    float factor = 1.0 - (comando.clutch / 255.0);

    if(factor < 0.05)
        return 0;
    int pwm = comando.throttle;

    if(pwm < 20)
        pwm=80;
    pwm *= factor;
    pwm = constrain(pwm, 0, LIMITE_MARCHA[marchaActiva]);
    return pwm;
}

//==================================================
// CALLBACK ESP NOW
// SOLO RECIBE
//==================================================

void recibirESPNow(const esp_now_recv_info_t *info, const uint8_t *datos, int len){
    if(len != sizeof(ControlPacket)){
        Serial.println("ERROR TAMANO");
        return;
    }
    memcpy((void*)&comando, datos, sizeof(ControlPacket));

    // GUARDAR SERVO
    servoPendiente = comando.servo;
    nuevoServo = true;
    ultimoPaqueteMs = millis();
}
//==================================================
// PROCESAR CONTROL
//==================================================

void procesarControl(){
    //----------------------
    // SERVO
    //----------------------
    int posicion = constrain(comando.servo, 70, 130);
    if(posicion != ultimoServo){
        direccion.write(posicion);
        ultimoServo = posicion;
    }

    //----------------------
    // MOTOR
    //----------------------

    motorEncendido = (comando.ignition == 1);
    bool embrague = comando.clutch >= UMBRAL_EMBRAGUE;
    cambiarMarcha(comando.gear,embrague);
    // Calcular PWM aquí
    uint8_t pwmMotor = calcularPWM(comando.throttle, comando.brake, comando.clutch);

    // Dirección motor
    if(marchaActiva == REVERSA){
        moverMotor(true,pwmMotor);
    }
    else{
        moverMotor(false,pwmMotor);
    }
}

//==================================================
// ESP NOW
//==================================================

void iniciarESPNow(){
    WiFi.mode(WIFI_STA);
    delay(100);
    WiFi.disconnect();
    if(esp_now_init() != ESP_OK){
        Serial.println("ERROR ESP NOW");
        while(true);
    }

    esp_err_t resultado =
    esp_now_register_recv_cb((esp_now_recv_cb_t)recibirESPNow);
    if(resultado == ESP_OK){
        Serial.println("CALLBACK ESP-NOW OK");
    }
    else{
        Serial.println("ERROR CALLBACK");
    }
    Serial.println("ESP-NOW LISTO");
}

void configurarDireccion(bool reversa, int pwm){
    if(reversa){
        // MOTOR 1 ATRAS
        ledcWrite(IN1,pwm);
        ledcWrite(IN2,0);
        // MOTOR 2 ATRAS
        ledcWrite(IN3,pwm);
        ledcWrite(IN4,0);
    }
    else{
        // MOTOR 1 ADELANTE
        ledcWrite(IN1,0);
        ledcWrite(IN2,pwm);
        // MOTOR 2 ADELANTE
        ledcWrite(IN3,0);
        ledcWrite(IN4,pwm);
    }
    direccionReversa = reversa;
    direccionConfigurada=true;
}

void iniciarAcelerometro(){
    Wire.begin(21,22);
    #if TIPO_SENSOR == 1
        // MPU6050
        Wire.beginTransmission(MPU6050_ADDR);
        Wire.write(0x6B);
        Wire.write(0);
        Wire.endTransmission();
        acelerometroDisponible = true;
        Serial.println("MPU6050 iniciado");
    #elif TIPO_SENSOR == 2
        // ADXL345
        acelerometroDisponible = accel.begin();
        if(acelerometroDisponible){
            accel.setRange(ADXL345_RANGE_16_G);
            accel.setDataRate(ADXL345_DATARATE_100_HZ);
            Serial.println("ADXL345 iniciado");
        }
        else{
            Serial.println("No se encontro ADXL345");
        }
    #endif
}

void leerInclinacionX(){
    if(!acelerometroDisponible)
        return;
    unsigned long ahora = millis();
    if(ahora - ultimaLecturaAcelerometroMs < INTERVALO_ACELEROMETRO_MS)
        return;
    ultimaLecturaAcelerometroMs = ahora;
    float x,y,z;
    #if TIPO_SENSOR == 1
        //=========================
        // MPU6050
        //=========================

        Wire.beginTransmission(MPU6050_ADDR);
        Wire.write(0x3B);
        Wire.endTransmission(false);
        Wire.requestFrom(MPU6050_ADDR,6,true);
        int16_t axRaw = (Wire.read()<<8)|Wire.read();
        int16_t ayRaw = (Wire.read()<<8)|Wire.read();
        int16_t azRaw = (Wire.read()<<8)|Wire.read();

        x = axRaw / 16384.0;
        y = ayRaw / 16384.0;
        z = azRaw / 16384.0;
        anguloX = (atan2f(y, sqrtf((x*x)+(z*z))) *180.0f / PI)*-1;
        //Serial.println(anguloX);
    #elif TIPO_SENSOR == 2
        //=========================
        // ADXL345
        //=========================
        sensors_event_t event;
        accel.getEvent(&event);
        x = event.acceleration.x / 9.80665;
        y = event.acceleration.y / 9.80665;
        z = event.acceleration.z / 9.80665;
        anguloX = atan2f(y, sqrtf((x*x)+(z*z))) *180.0f / PI;
        //Serial.println(anguloX);
    #endif 
}

//--------------------------------------------------
// Control por inclinación
//--------------------------------------------------

void aplicarPendiente(uint8_t throttle, uint8_t brake, uint8_t clutchActual){
    // FRENO SIEMPRE GANA
    if(brake >= UMBRAL_FRENO){
        detenerMotores();
        return;
    }

    // EMBRAGUE TOTALMENTE PISADO
    if(clutchActual > 240){
        if(anguloX > PENDIENTE_UMBRAL){
            configurarDireccion(true, PWM_PENDIENTE);
            return;
        }

        if(anguloX < -PENDIENTE_UMBRAL){
            configurarDireccion(false, PWM_PENDIENTE);
            return;
        }
        detenerMotores();
        return;
    }

    // ACELERADOR SIEMPRE GANA
    if(throttle > ZONA_MUERTA_ACELERADOR && marchaActiva != 0){
        uint8_t pwm = map(throttle, ZONA_MUERTA_ACELERADOR, 255, 80, 220);
        if(marchaActiva == marchareversa){
            configurarDireccion(true,pwm);
        }
        else{
            configurarDireccion(
                false,
                pwm
            );
        }
        return;
    }

    // NEUTRO + PENDIENTE
    if(marchaActiva == 0){
        // Pendiente positiva
        if(anguloX > PENDIENTE_UMBRAL){
            configurarDireccion(true,PWM_PENDIENTE);
        }
        // Pendiente negativa
        else if(anguloX < -PENDIENTE_UMBRAL){
            configurarDireccion(false,PWM_PENDIENTE);
        }
        else
        {
            detenerMotores();
        }
        return;
    }

    // PENDIENTE POSITIVA
    if(anguloX > PENDIENTE_UMBRAL){
        configurarDireccion(true, PWM_PENDIENTE);
        return;
    }

    // PENDIENTE NEGATIVA
    if(anguloX < -PENDIENTE_UMBRAL){
        configurarDireccion(false,PWM_PENDIENTE );
        return;
    }
    detenerMotores();
}
//==================================================
// SETUP
//==================================================

void setup(){
    Serial.begin(115200);
    delay(3000);
    iniciarAcelerometro();
    //----------------------
    // SERVO PRIMERO
    //----------------------
    direccion.setPeriodHertz(50);
    direccion.attach(SERVO_PIN, 500, 2500);
    delay(500);
    direccion.write(100);
    ultimoServo=100;
    //----------------------
    // PUENTE H
    //----------------------
    pinMode(ENA,OUTPUT);
    pinMode(ENB,OUTPUT);
    digitalWrite(ENA,HIGH);
    digitalWrite(ENB,HIGH);
    ledcAttach(IN1,5000,8);
    ledcAttach(IN2,5000,8);
    ledcAttach(IN3,5000,8);
    ledcAttach(IN4,5000,8);
    detenerMotores();
    //----------------------
    // ESP NOW
    //----------------------
    iniciarESPNow();
    ultimoPaqueteMs=millis();
}

//==================================================
// LOOP
//==================================================

void loop(){
    // Leer sensor
    leerInclinacionX();
    // FRENO TIENE PRIORIDAD ABSOLUTA
    if(comando.brake >= UMBRAL_FRENO){
        detenerMotores();
        delay(5);
        return;
    }
    // Control ESP-NOW:
    // servo, marcha, ignition, etc.
    procesarControl();
    aplicarPendiente(comando.throttle,comando.brake,comando.clutch);
    // Failsafe ESP-NOW
    if(millis() - ultimoPaqueteMs > TIMEOUT_MS){
        detenerMotores();
        motorEncendido = false;
        marchaActiva = 0;
    }
    delay(5);
}