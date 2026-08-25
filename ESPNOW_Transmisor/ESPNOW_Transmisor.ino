#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>


//==================================================
// LED MAESTRO
//==================================================

#define LED_PIN 2

bool estadoLed = false;
int ultimoBoton = -1;



//==================================================
// MAC CARRO 1
//==================================================

uint8_t MAC_CARRO1[] =
{
  0xB0,
  0xCB,
  0xD8,
  0xD0,
  0x52,
  0x44
};


// CARRO 2

uint8_t MAC_CARRO2[] =
{
  0xF4,
  0x2D,
  0xC9,
  0x6B,
  0x10,
  0x44
};




//==================================================
// PAQUETE
// DEBE COINCIDIR CON EL CARRO
//==================================================


typedef struct
{

uint8_t id_destino;

uint8_t servo;

uint8_t throttle;

uint8_t brake;

uint8_t clutch;

uint8_t gear;

uint8_t ignition;

uint8_t checksum;


}ControlPacket;



ControlPacket paquete;


String entrada="";





//==================================================
// AGREGAR PEER
//==================================================

void agregarPeer(uint8_t *mac)

{

esp_now_peer_info_t peer={};


memcpy(
peer.peer_addr,
mac,
6
);


peer.channel=0;

peer.encrypt=false;



if(
esp_now_add_peer(&peer)
!= ESP_OK
)

{

Serial.println(
"Error agregando peer"
);

}


}





//==================================================
// CALLBACK ENVIO
//==================================================

void envioEstado(

const wifi_tx_info_t *info,

esp_now_send_status_t estado

)

{

}





//==================================================
// OBTENER VALORES
//==================================================

int obtenerValor(

String texto,

String etiqueta

)

{

int inicio =
texto.indexOf(etiqueta);



if(inicio < 0)

return 0;



inicio += etiqueta.length();



int fin =
texto.indexOf(
";",
inicio
);



if(fin < 0)

fin = texto.length();



return texto.substring(
inicio,
fin
).toInt();

}







//==================================================
// ENVIAR CARRO
//==================================================


void enviarCarro(

uint8_t *mac,

String texto,

uint8_t idCarro

)

{


int steer =
obtenerValor(
texto,
"STEER:"
);



int throttle =
obtenerValor(
texto,
"THROTTLE:"
);



int brake =
obtenerValor(
texto,
"BRAKE:"
);



int clutch =
obtenerValor(
texto,
"CLUTCH:"
);



int gear =
obtenerValor(
texto,
"GEAR:"
);



int ignition =
obtenerValor(
texto,
"IGNITION:"
);





//-----------------------------
// ARMAR PAQUETE
//-----------------------------


paquete.id_destino = idCarro;



paquete.servo =
constrain(
steer,
70,
130
);



paquete.throttle =
constrain(
throttle,
0,
255
);



paquete.brake =
constrain(
brake,
0,
255
);



paquete.clutch =
constrain(
clutch,
0,
255
);



if(gear < 0)
gear = 0;


if(gear > 6)
gear = 0;



paquete.gear = gear;



paquete.ignition =
ignition;



// checksum

paquete.checksum =

paquete.id_destino ^

paquete.servo ^

paquete.throttle ^

paquete.brake ^

paquete.clutch ^

paquete.gear ^

paquete.ignition;





esp_now_send(

mac,

(uint8_t*)&paquete,

sizeof(paquete)

);




// DEBUG

Serial.print("ID:");
Serial.print(paquete.id_destino);

Serial.print(" SERVO:");
Serial.print(paquete.servo);

Serial.print(" TH:");
Serial.print(paquete.throttle);

Serial.print(" BR:");
Serial.print(paquete.brake);

Serial.print(" CL:");
Serial.print(paquete.clutch);

Serial.print(" G:");
Serial.print(paquete.gear);

Serial.print(" IGN:");
Serial.println(paquete.ignition);



}







//==================================================
// PROCESAR SERIAL
//==================================================

void procesarSerial(

String texto

)

{


int boton =

obtenerValor(
texto,
"BUTTON:"
);





// LED BOTON 5

if(
boton == 5 &&
ultimoBoton != 5
)

{

estadoLed =
!estadoLed;


digitalWrite(
LED_PIN,
estadoLed
);


Serial.print("LED ");

Serial.println(
estadoLed ?
"ON":
"OFF"
);

}


ultimoBoton = boton;





if(
texto.startsWith(
"CARRO1"
)
)

{

enviarCarro(
MAC_CARRO1,
texto,
1
);

}



else if(
texto.startsWith(
"CARRO2"
)
)

{

enviarCarro(
MAC_CARRO2,
texto,
2
);

}


}







//==================================================
// SETUP
//==================================================

void setup()

{

Serial.begin(115200);



pinMode(
LED_PIN,
OUTPUT
);


digitalWrite(
LED_PIN,
LOW
);



WiFi.mode(
WIFI_STA
);



if(
esp_now_init()
!= ESP_OK
)

{

Serial.println(
"ERROR ESP NOW"
);

while(true);

}



esp_now_register_send_cb(
envioEstado
);



agregarPeer(
MAC_CARRO1
);

agregarPeer(
MAC_CARRO2
);

Serial.println(
"MAESTRO LISTO"
);


}






//==================================================
// LOOP
//==================================================

void loop()

{


while(
Serial.available()
)

{


char c =
Serial.read();



if(c=='\n')

{


procesarSerial(
entrada
);



entrada="";


}

else

{

entrada += c;

}


}


}