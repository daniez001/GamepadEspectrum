/*
* ESpectrum: https://github.com/EremusOne/ESPectrum
* PS2Dev library: https://github.com/Harvie/ps2dev
* Bluepad32 library: https://github.com/ricardoquesada/bluepad32
* keycodes for ps2/dev: https://web.archive.org/web/20070210083447/http://www.computer-engineering.org/ps2keyboard/scancodes2.html
*/

#include <Bluepad32.h>
#include <ps2dev.h>

// =====================================
// CONFIGURACION GENERAL
// =====================================

PS2dev keyboard(19, 18); // CLK, DATA

ControllerPtr mando = nullptr;

const byte led_gpio = 2;

const int retardo = 15; // retardo entre envios de codigos PS/2

bool sel_kempston = false;

unsigned long last_ms = 0;

#define ZONA_MUERTA 500

// =====================================
// BOTONES DEL MANDO BLUETOOTH
// =====================================

#define BTN_A   0x02
#define BTN_B   0x01
#define BTN_X   0x08
#define BTN_Y   0x04
#define BTN_L   0x10
#define BTN_R   0x20
#define BTN_ZL  0x40
#define BTN_ZR  0x80

// R3: pulsacion joystick derecho
#define BTN_R3  0x0200

// =====================================
// CRUCETA
// =====================================

#define DPAD_UP     0x01
#define DPAD_DOWN   0x02
#define DPAD_RIGHT  0x04
#define DPAD_LEFT   0x08

// =====================================
// CODIGOS KEMPSTON
// =====================================

// LEFT, RIGHT, UP, DOWN,
// START, MODE, A, B, C, X, Y, Z

const int kempston[12] = {
  0x40, 0x41, 0x42, 0x43,
  0x44, 0x45, 0x46, 0x47,
  0x48, 0x49, 0x4A, 0x4B
};

// =====================================
// CODIGOS TECLADO PS/2
// =====================================

const int ps2codes[12] = {
  0x6B, 0x74, 0x75, 0x72,
  0x06, 0x04, 0x5A, 0x76,
  0x0C, 0x05, 0x5A, 0x03
};

// Estados independientes
bool pulsadoKempston[12] = {false};
bool pulsadoPS2[12] = {false};

// =====================================
// CONEXION BLUETOOTH
// =====================================

void onConnectedGamepad(ControllerPtr gp) {

  mando = gp;

  Serial.println("Mando conectado");
}

void onDisconnectedGamepad(ControllerPtr gp) {

  if (mando == gp) {
    mando = nullptr;
  }

  for (int n = 0; n < 12; n++) {
    pulsadoKempston[n] = false;
  }

  for (int n = 0; n < 12; n++) {
    pulsadoPS2[n] = false;
  }

  Serial.println("Mando desconectado");
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  keyboard.keyboard_init();

  pinMode(led_gpio, OUTPUT);
  digitalWrite(led_gpio, LOW);

  BP32.setup(
    &onConnectedGamepad,
    &onDisconnectedGamepad
  );

  last_ms = millis();

  Serial.println("Adaptador iniciado");
  Serial.println("Modo inicial: PS/2");
}

// =====================================
// LOOP PRINCIPAL
// =====================================

void loop() {

  BP32.update();

  if (mando == nullptr || !mando->isConnected()) {
    return;
  }

  if (!mando->hasData()) {
    return;
  }

  // Lectura del mando
  uint16_t botones = mando->buttons();

  uint8_t cruceta = mando->dpad();

  int joystickX = mando->axisX();
  int joystickY = mando->axisY();


  // ===================================
  // CAMBIO DE MODO CON R3
  // ===================================

  static bool r3_anterior = false;

  bool r3_actual = (botones & BTN_R3) != 0;

  if (r3_actual && !r3_anterior &&
      millis() - last_ms > 500) {

    last_ms = millis();


    
 
    //BORRAMOS LAS PULSACIONES AL CAMBIAR DE MODO

     if (sel_kempston) { 
      for (int n = 0; n < 12; n++) {
        //Liberamos Kempston
        keyboard.write(0xE2);
        delay(retardo);
        keyboard.write(0xF0);
        delay(retardo);
        keyboard.write(kempston[n]);
        //delay(retardo);
      }
     }
  else{
      for (int n = 0; n < 12; n++) {
        //liberamos teclas PS2
        keycode_extra(n);
        keyboard.write(0xF0);
        delay(retardo);
        keyboard.write(ps2codes[n]);
        //delay(retardo);
      }
     }

     sel_kempston = !sel_kempston;
     
    // LED del ESP32
    digitalWrite(led_gpio, sel_kempston ? HIGH : LOW);

    // Indicadores del mando Bluetooth
    if (sel_kempston) {
      mando->setPlayerLEDs(0x0F);  // Todos los LED encendidos
    } else {
      mando->setPlayerLEDs(0x01);  // Solo LED superior
    }

  }

  r3_anterior = r3_actual;

  // ===================================
  // DIRECCIONES
  // ===================================

  bool izquierda =
    (cruceta & DPAD_LEFT) ||
    (joystickX < -ZONA_MUERTA);

  bool derecha =
    (cruceta & DPAD_RIGHT) ||
    (joystickX > ZONA_MUERTA);

  bool arriba =
    (cruceta & DPAD_UP) ||
    (joystickY < -ZONA_MUERTA);

  bool abajo =
    (cruceta & DPAD_DOWN) ||
    (joystickY > ZONA_MUERTA);

  // ===================================
  // 12 CONTROLES KEMPSTON
  // ===================================

  bool mandokempston[12] = {

    izquierda,                    // LEFT
    derecha,                      // RIGHT
    arriba,                       // UP
    abajo,                        // DOWN

    (bool)(botones & BTN_L),      // START
    (bool)(botones & BTN_R),      // MODE
    (bool)(botones & BTN_A),      // A
    (bool)(botones & BTN_B),      // B
    (bool)(botones & BTN_ZL),     // C
    (bool)(botones & BTN_X),      // X
    (bool)(botones & BTN_Y),      // Y
    (bool)(botones & BTN_ZR)      // Z
  };

  // ===================================
  // 12 CONTROLES TECLADO PS/2
  // ===================================

  bool mandops2[12] = {

    izquierda,                    // LEFT
    derecha,                      // RIGHT
    arriba,                       // UP
    abajo,                        // DOWN
    
    (bool)(botones & BTN_L),      // F2
    (bool)(botones & BTN_R),      // F3
    (bool)(botones & BTN_A),      // ENTER
    (bool)(botones & BTN_B),      // ESC
    (bool)(botones & BTN_ZL),     // F4
    (bool)(botones & BTN_X),      // F1
    (bool)(botones & BTN_Y),      // ENTER
    (bool)(botones & BTN_ZR)      // F5
  };

  // ===================================
  // PROCESAMIENTO SEGUN MODO
  // ===================================

  if (sel_kempston) {

    procesa_kempston(mandokempston);

  } else {

    procesa_cursor(mandops2);
  }
}

// =====================================
// PROCESAR KEMPSTON
// =====================================

void procesa_kempston(bool gamepad[]) {

  for (int n = 0; n < 12; n++) {

    // PULSAR
    if (gamepad[n] && !pulsadoKempston[n]) {

      keyboard.write(0xE2);
      delay(retardo);

      keyboard.write(kempston[n]);
      delay(retardo);

      pulsadoKempston[n] = true;
    }

    // SOLTAR
    if (!gamepad[n] && pulsadoKempston[n]) {

      keyboard.write(0xE2);
      delay(retardo);

      keyboard.write(0xF0);
      delay(retardo);

      keyboard.write(kempston[n]);
      delay(retardo);

      pulsadoKempston[n] = false;
    }
  }
}

// =====================================
// PROCESAR TECLADO PS/2
// =====================================

void procesa_cursor(bool gamepad[]) {

  for (int n = 0; n < 12; n++) {

    // PULSAR TECLA
    if (gamepad[n] && !pulsadoPS2[n]) {

      keycode_extra(n);

      keyboard.write(ps2codes[n]);
      delay(retardo);

      pulsadoPS2[n] = true;
    }

    // SOLTAR TECLA
    if (!gamepad[n] && pulsadoPS2[n]) {

      keycode_extra(n);

      keyboard.write(0xF0);
      delay(retardo);

      keyboard.write(ps2codes[n]);
      delay(retardo);

      pulsadoPS2[n] = false;
    }
  }
}

// =====================================
// CODIGOS EXTENDIDOS PS/2
// =====================================

void keycode_extra(int n) {

  if (n < 4 ) {
    keyboard.write(0xE0);
    delay(retardo);
  }
}
