#include <Arduino.h>
#include <string.h>
#include <stdlib.h>

// ============================================================
// PINES
// ============================================================

const uint8_t PIN_SPEED = 9;   // Amarillo: comando PFM
const uint8_t PIN_FG    = 2;   // Gris: salida FG

// ============================================================
// CONFIGURACIÓN DEL MOTOR
// ============================================================

const unsigned long MIN_FREQUENCY   = 500;
const unsigned long MAX_FREQUENCY   = 25000;
const unsigned long START_FREQUENCY = 500;

// Valores que ya probamos y funcionan bien
unsigned long UP_STEP_HZ   = 500;
unsigned long UP_TIME_MS   = 1;

unsigned long DOWN_STEP_HZ = 900;
unsigned long DOWN_TIME_MS = 30;

// ============================================================
// ESTADO DEL MOTOR
// ============================================================

bool motorRunning = false;

unsigned long actualFrequency = 0;
unsigned long targetFrequency = 0;

unsigned long lastRampUpdate = 0;

// ============================================================
// FG
// ============================================================

volatile unsigned long fgPulses = 0;

unsigned long lastFGMeasurement = 0;

const unsigned long FG_INTERVAL_MS = 100;

bool fgEnabled = true;

// ============================================================
// SERIAL
// ============================================================

char commandBuffer[40];
uint8_t commandIndex = 0;

// ============================================================
// PROTOTIPOS
// ============================================================

void processCommand(char *command);

void setTargetFrequency(unsigned long frequency);

void updateRamp(void);

void stopMotor(void);

void printStatus(void);

void printHelp(void);

void updateFGMeasurement(void);

void fgISR(void);

// ============================================================
// SETUP
// ============================================================

void setup()
{
    Serial.begin(115200);

    // --------------------------------------------------------
    // SPEED / PFM
    // --------------------------------------------------------

    pinMode(PIN_SPEED, OUTPUT);

    noTone(PIN_SPEED);

    digitalWrite(PIN_SPEED, LOW);

    // --------------------------------------------------------
    // FG
    //
    // El BD63000 tiene salida FG open-drain.
    // INPUT_PULLUP mantiene D2 en HIGH y el driver lo lleva
    // a LOW cuando genera cada pulso.
    // --------------------------------------------------------

    pinMode(PIN_FG, INPUT_PULLUP);

    attachInterrupt(
        digitalPinToInterrupt(PIN_FG),
        fgISR,
        FALLING
    );

    // --------------------------------------------------------

    Serial.println();
    Serial.println("========================================");
    Serial.println("NIDEC 24H055M020 - PFM + FG TEST");
    Serial.println("========================================");

    printHelp();
}

// ============================================================
// LOOP
// ============================================================

void loop()
{
    // Actualiza la rampa del motor
    updateRamp();

    // Mide la señal FG
    updateFGMeasurement();

    // --------------------------------------------------------
    // LECTURA DEL SERIAL
    // --------------------------------------------------------

    while (Serial.available() > 0)
    {
        char c = Serial.read();

        if (c == '\n' || c == '\r')
        {
            if (commandIndex > 0)
            {
                commandBuffer[commandIndex] = '\0';

                processCommand(commandBuffer);

                commandIndex = 0;
            }
        }
        else
        {
            if (commandIndex < sizeof(commandBuffer) - 1)
            {
                commandBuffer[commandIndex] = c;
                commandIndex++;
            }
        }
    }
}

// ============================================================
// INTERRUPCIÓN FG
// ============================================================

void fgISR()
{
    fgPulses++;
}

// ============================================================
// MEDICIÓN FG
// ============================================================

void updateFGMeasurement()
{
    if (!fgEnabled)
    {
        return;
    }

    unsigned long now = millis();

    if (now - lastFGMeasurement >= FG_INTERVAL_MS)
    {
        lastFGMeasurement = now;

        // Copiamos el contador de forma atómica
        noInterrupts();

        unsigned long pulses = fgPulses;

        fgPulses = 0;

        interrupts();

        // Estamos contando durante 500 ms.
        //
        // frecuencia = pulsos / 0.5 segundos
        //
        // frecuencia = pulsos * 2

        float fgFrequency =
            (pulses * 1000.0f) / FG_INTERVAL_MS;

        Serial.print("PFM actual: ");
        Serial.print(actualFrequency);

        Serial.print(" Hz   |   FG pulsos: ");
        Serial.print(pulses);

        Serial.print("   |   FG: ");
        Serial.print(fgFrequency, 1);

        Serial.println(" Hz");
    }
}

// ============================================================
// PROCESAR COMANDOS
// ============================================================

void processCommand(char *command)
{
    // --------------------------------------------------------
    // PFM
    // Ejemplo:
    // PFM 20000
    // --------------------------------------------------------

    if (strncmp(command, "PFM ", 4) == 0)
    {
        unsigned long frequency = atol(command + 4);

        setTargetFrequency(frequency);

        return;
    }

    // --------------------------------------------------------
    // STOP
    // --------------------------------------------------------

    if (strcmp(command, "STOP") == 0)
    {
        stopMotor();

        return;
    }

    // --------------------------------------------------------
    // Cambiar UP STEP
    // Ejemplo:
    // USTEP 500
    // --------------------------------------------------------

    if (strncmp(command, "USTEP ", 6) == 0)
    {
        UP_STEP_HZ = atol(command + 6);

        Serial.print("UP STEP = ");
        Serial.print(UP_STEP_HZ);
        Serial.println(" Hz");

        return;
    }

    // --------------------------------------------------------
    // Cambiar UP TIME
    // Ejemplo:
    // UTIME 1
    // --------------------------------------------------------

    if (strncmp(command, "UTIME ", 6) == 0)
    {
        UP_TIME_MS = atol(command + 6);

        Serial.print("UP TIME = ");
        Serial.print(UP_TIME_MS);
        Serial.println(" ms");

        return;
    }

    // --------------------------------------------------------
    // Cambiar DOWN STEP
    // Ejemplo:
    // DSTEP 900
    // --------------------------------------------------------

    if (strncmp(command, "DSTEP ", 6) == 0)
    {
        DOWN_STEP_HZ = atol(command + 6);

        Serial.print("DOWN STEP = ");
        Serial.print(DOWN_STEP_HZ);
        Serial.println(" Hz");

        return;
    }

    // --------------------------------------------------------
    // Cambiar DOWN TIME
    // Ejemplo:
    // DTIME 30
    // --------------------------------------------------------

    if (strncmp(command, "DTIME ", 6) == 0)
    {
        DOWN_TIME_MS = atol(command + 6);

        Serial.print("DOWN TIME = ");
        Serial.print(DOWN_TIME_MS);
        Serial.println(" ms");

        return;
    }

    // --------------------------------------------------------
    // Activar impresión FG
    // --------------------------------------------------------

    if (strcmp(command, "FGON") == 0)
    {
        fgEnabled = true;

        Serial.println("FG measurement ON");

        return;
    }

    // --------------------------------------------------------
    // Desactivar impresión FG
    // --------------------------------------------------------

    if (strcmp(command, "FGOFF") == 0)
    {
        fgEnabled = false;

        Serial.println("FG measurement OFF");

        return;
    }

    // --------------------------------------------------------
    // STATUS
    // --------------------------------------------------------

    if (strcmp(command, "STATUS") == 0)
    {
        printStatus();

        return;
    }

    // --------------------------------------------------------
    // HELP
    // --------------------------------------------------------

    if (strcmp(command, "HELP") == 0)
    {
        printHelp();

        return;
    }

    // --------------------------------------------------------

    Serial.println("Comando desconocido.");

    Serial.println("Escribi HELP.");
}

// ============================================================
// DEFINIR FRECUENCIA OBJETIVO
// ============================================================

void setTargetFrequency(unsigned long frequency)
{
    if (frequency < MIN_FREQUENCY)
    {
        frequency = MIN_FREQUENCY;
    }

    if (frequency > MAX_FREQUENCY)
    {
        frequency = MAX_FREQUENCY;
    }

    targetFrequency = frequency;

    // --------------------------------------------------------
    // SI EL MOTOR ESTABA DETENIDO
    //
    // Siempre arrancamos desde 500 Hz.
    // Nunca le mandamos directamente 20 kHz desde STOP.
    // --------------------------------------------------------

    if (!motorRunning)
    {
        actualFrequency = START_FREQUENCY;

        tone(
            PIN_SPEED,
            actualFrequency
        );

        motorRunning = true;

        lastRampUpdate = millis();

        Serial.print("START -> ");
        Serial.print(actualFrequency);
        Serial.println(" Hz");
    }

    Serial.print("Target -> ");
    Serial.print(targetFrequency);
    Serial.println(" Hz");
}

// ============================================================
// RAMPA
// ============================================================

void updateRamp()
{
    if (!motorRunning)
    {
        return;
    }

    unsigned long now = millis();

    // ========================================================
    // SUBIDA
    // ========================================================

    if (actualFrequency < targetFrequency)
    {
        if (now - lastRampUpdate < UP_TIME_MS)
        {
            return;
        }

        lastRampUpdate = now;

        unsigned long difference =
            targetFrequency - actualFrequency;

        if (difference <= UP_STEP_HZ)
        {
            actualFrequency = targetFrequency;
        }
        else
        {
            actualFrequency += UP_STEP_HZ;
        }

        tone(
            PIN_SPEED,
            actualFrequency
        );

        return;
    }

    // ========================================================
    // BAJADA
    // ========================================================

    if (actualFrequency > targetFrequency)
    {
        if (now - lastRampUpdate < DOWN_TIME_MS)
        {
            return;
        }

        lastRampUpdate = now;

        unsigned long difference =
            actualFrequency - targetFrequency;

        if (difference <= DOWN_STEP_HZ)
        {
            actualFrequency = targetFrequency;
        }
        else
        {
            actualFrequency -= DOWN_STEP_HZ;
        }

        tone(
            PIN_SPEED,
            actualFrequency
        );

        return;
    }
}

// ============================================================
// STOP
// ============================================================

void stopMotor()
{
    noTone(PIN_SPEED);

    digitalWrite(
        PIN_SPEED,
        LOW
    );

    motorRunning = false;

    actualFrequency = 0;

    targetFrequency = 0;

    Serial.println("STOP");
}

// ============================================================
// STATUS
// ============================================================

void printStatus()
{
    Serial.println();
    Serial.println("---------- STATUS ----------");

    Serial.print("Motor running: ");

    if (motorRunning)
    {
        Serial.println("YES");
    }
    else
    {
        Serial.println("NO");
    }

    Serial.print("Actual PFM: ");
    Serial.print(actualFrequency);
    Serial.println(" Hz");

    Serial.print("Target PFM: ");
    Serial.print(targetFrequency);
    Serial.println(" Hz");

    Serial.print("UP STEP: ");
    Serial.print(UP_STEP_HZ);
    Serial.println(" Hz");

    Serial.print("UP TIME: ");
    Serial.print(UP_TIME_MS);
    Serial.println(" ms");

    Serial.print("DOWN STEP: ");
    Serial.print(DOWN_STEP_HZ);
    Serial.println(" Hz");

    Serial.print("DOWN TIME: ");
    Serial.print(DOWN_TIME_MS);
    Serial.println(" ms");

    Serial.println("----------------------------");
    Serial.println();
}

// ============================================================
// HELP
// ============================================================

void printHelp()
{
    Serial.println();
    Serial.println("COMANDOS:");
    Serial.println();

    Serial.println("PFM 500");
    Serial.println("PFM 1000");
    Serial.println("PFM 5000");
    Serial.println("PFM 10000");
    Serial.println("PFM 15000");
    Serial.println("PFM 20000");

    Serial.println();

    Serial.println("STOP");

    Serial.println();

    Serial.println("USTEP 500");
    Serial.println("UTIME 1");

    Serial.println();

    Serial.println("DSTEP 900");
    Serial.println("DTIME 30");

    Serial.println();

    Serial.println("FGON");
    Serial.println("FGOFF");

    Serial.println();

    Serial.println("STATUS");
    Serial.println("HELP");

    Serial.println();
}