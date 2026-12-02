#include <Arduino.h>
#include <string.h>
#include <stdio.h>

const int LASER = 17;
const int RECEIVER = 34;
const int THRESHOLD = 1250;
const uint8_t SYNC = 0xD3;

char role = 0;
bool testMode = false;

uint32_t bitUs = 1000;
uint32_t lastPC = 0;
uint32_t startedMs = 0;

uint8_t latest[5] = {128, 128, 128, 0, 128};
uint8_t sequence = 0;

uint32_t sent = 0;
uint32_t received = 0;
uint32_t bad = 0;
uint32_t minimum = 0;
uint32_t maximum = 0;
uint64_t totalRTT = 0;

char command[96];
int used = 0;

uint8_t crc8(const uint8_t* data, int count) {
    uint8_t crc = 0;

    for (int i = 0; i < count; ++i) {
        crc ^= data[i];

        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 128)
                ? uint8_t((crc << 1) ^ 0x07)
                : uint8_t(crc << 1);
        }
    }

    return crc;
}

void readPC() {
    while (Serial.available()) {
        char c = char(Serial.read());

        if (c == '\r') continue;

        if (c != '\n') {
            if (used < 95) command[used++] = c;
            else used = 0;
            continue;
        }

        command[used] = 0;
        used = 0;

        char nextRole = 0;
        unsigned rate = 0;
        unsigned mode = 0;
        unsigned data[5] = {};

        if (sscanf(command, "C %c %u %u",
                   &nextRole, &rate, &mode) == 3
            && (nextRole == 'A' || nextRole == 'B')
            && (rate == 100 || rate == 250 || rate == 500
                || rate == 1000 || rate == 2000)) {

            role = nextRole;
            bitUs = 1000000 / rate;
            testMode = mode != 0;

            sent = received = bad = minimum = maximum = 0;
            totalRTT = 0;
            sequence = 0;

            lastPC = millis();
            startedMs = lastPC;

            Serial.printf("READY %c %u\n", role, rate);

        } else if (sscanf(command, "D %u %u %u %u %u",
                          &data[0], &data[1], &data[2],
                          &data[3], &data[4]) == 5) {

            for (int i = 0; i < 5; ++i) {
                latest[i] = uint8_t(data[i]);
            }

            lastPC = millis();

        } else if (command[0] == 'X') {
            role = 0;
            digitalWrite(LASER, LOW);

        } else if (command[0] == '?') {
            Serial.printf("ADC %d\n", analogRead(RECEIVER));
        }
    }
}

bool light() {
    return analogRead(RECEIVER) < THRESHOLD;
}

void waitUntil(uint32_t when) {
    while ((int32_t)(micros() - when) < 0) {}
}

void sendByte(uint8_t value) {
    uint32_t start = micros();

    digitalWrite(LASER, HIGH);
    waitUntil(start + bitUs);

    for (int bit = 0; bit < 8; ++bit) {
        digitalWrite(LASER, (value >> bit) & 1);
        waitUntil(start + (bit + 2) * bitUs);
    }

    digitalWrite(LASER, LOW);
    waitUntil(start + 10 * bitUs);
}

void sendPacket(const uint8_t packet[8]) {
    digitalWrite(LASER, LOW);
    waitUntil(micros() + 4 * bitUs);

    for (int i = 0; i < 8; ++i) {
        sendByte(packet[i]);
    }
}

bool readByte(uint8_t& value, uint32_t deadline) {
    while (!light()) {
        readPC();

        if ((int32_t)(millis() - deadline) >= 0) {
            return false;
        }

        delayMicroseconds(10);
    }

    uint32_t start = micros();

    waitUntil(start + bitUs / 2);
    if (!light()) return false;

    value = 0;

    for (int bit = 0; bit < 8; ++bit) {
        waitUntil(start + (bit + 1) * bitUs + bitUs / 2);

        if (light()) {
            value |= uint8_t(1 << bit);
        }
    }

    waitUntil(start + 9 * bitUs + bitUs / 2);

    return !light();
}

bool readPacket(uint8_t packet[8], uint32_t timeoutMs) {
    uint32_t deadline = millis() + timeoutMs;

    while ((int32_t)(millis() - deadline) < 0) {
        uint8_t first = 0;

        if (!readByte(first, deadline) || first != SYNC) {
            continue;
        }

        packet[0] = first;
        bool complete = true;

        for (int i = 1; i < 8; ++i) {
            if (!readByte(packet[i],
                          millis() + 12 * bitUs / 1000 + 20)) {
                complete = false;
                break;
            }
        }

        if (complete && crc8(packet, 7) == packet[7]) {
            return true;
        }

        if (complete) ++bad;
    }

    return false;
}

void report(const uint8_t packet[8]) {
    Serial.printf("R %u %u %u %u %u %u\n",
        unsigned(packet[1]), unsigned(packet[2]),
        unsigned(packet[3]), unsigned(packet[4]),
        unsigned(packet[5]), unsigned(packet[6]));
}

void setup() {
    pinMode(LASER, OUTPUT);
    digitalWrite(LASER, LOW);

    Serial.begin(115200);
    analogReadResolution(12);
    analogSetPinAttenuation(RECEIVER, ADC_11db);
}

void loop() {
    readPC();

    if (role && millis() - lastPC > 3000) {
        role = 0;
        digitalWrite(LASER, LOW);
    }

    if (!role) {
        delay(1);
        return;
    }

    uint8_t packet[8] = {SYNC, 0, 0, 0, 0, 0, 0, 0};

    if (role == 'B') {
        if (readPacket(packet, 100) && role == 'B') {
            report(packet);
            readPC();

            if (!testMode) {
                memcpy(packet + 2, latest, 5);
            }

            packet[7] = crc8(packet, 7);

            waitUntil(micros() + 4 * bitUs);
            sendPacket(packet);
        }

    } else {
        packet[1] = sequence++;
        memcpy(packet + 2, latest, 5);
        packet[7] = crc8(packet, 7);

        uint8_t reply[8];
        ++sent;

        uint32_t start = micros();
        sendPacket(packet);

        bool ok = readPacket(reply, 100 * bitUs / 1000 + 150);
        ok = ok && reply[1] == packet[1];

        if (ok && testMode) {
            ok = memcmp(reply + 2, packet + 2, 5) == 0;
        }

        if (ok) {
            uint32_t rtt = micros() - start;

            ++received;
            totalRTT += rtt;

            if (received == 1 || rtt < minimum) minimum = rtt;
            if (rtt > maximum) maximum = rtt;

            report(reply);
        }

        Serial.printf("STAT %u %u %u %u %u %u %u\n",
            unsigned(sent), unsigned(received), unsigned(bad),
            unsigned(received ? totalRTT / received : 0),
            unsigned(minimum), unsigned(maximum),
            unsigned(millis() - startedMs));

        readPC();
        waitUntil(micros() + 4 * bitUs);
    }
}