#include <Arduino.h>
#include <WiFi.h>
#include <ESPUI.h>
#include "secrets.h"

#include <Adafruit_MCP2515.h>
#include "protocol.h"

#define CS_PIN    5
#define CAN_BAUDRATE (250000)
Adafruit_MCP2515 mcp(CS_PIN);

IPAddress apIP(192, 168, 4, 1);

const char* hostname = "espui";

struct MotorInfo 
{
    int BrakeKey;
    bool BrakeValue;
    int ThrottleKey;
    int ThrottleValue;
    int FreewheelKey;
};

MotorInfo motorInfo[6];

uint16_t separator[6];
uint16_t brake[6];
uint16_t freewheel[6];
uint16_t throttle[6];
uint16_t connectButton;
uint16_t sendButton;

void generalCallback(Control *sender, int type);
int FindID(int guid);
bool startCan();

void setup(void)
{
    ESPUI.setVerbosity(Verbosity::VerboseJSON);
    Serial.begin(115200);

    WiFi.setHostname(hostname);

    // try to connect to existing network
    WiFi.begin(ssid, password);
    Serial.print("\n\nTry to connect to existing network");

    {
        uint8_t timeout = 10;

        // Wait for connection, 5s timeout
        do
        {
            delay(500);
            Serial.print(".");
            timeout--;
        } while (timeout && WiFi.status() != WL_CONNECTED);

        // not connected -> create hotspot
        if (WiFi.status() != WL_CONNECTED)
        {
            Serial.print("\n\nCreating hotspot");

            WiFi.mode(WIFI_AP);
            delay(100);
            WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));

            uint32_t chipid = 0;
            for (int i = 0; i < 17; i = i + 8)
            {
                chipid |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;
            }

            char ap_ssid[25];
            snprintf(ap_ssid, 26, "ESPUI-%08X", chipid);
            WiFi.softAP(ap_ssid);

            timeout = 5;

            do
            {
                delay(500);
                Serial.print(".");
                timeout--;
            } while (timeout);
        }
    }

    Serial.println("\n\nWiFi parameters:");
    Serial.print("Mode: ");
    Serial.println(WiFi.getMode() == WIFI_AP ? "Station" : "Client");
    Serial.print("IP address: ");
    Serial.println(WiFi.getMode() == WIFI_AP ? WiFi.softAPIP() : WiFi.localIP());
    
	String smallCardStyle = "min-width: 100px;";
	String mediumCardStyle = "min-width: 250px;";
	
    connectButton = ESPUI.addControl(Button, "Connect CAN", "Connect", ControlColor::Dark, Control::noParent, generalCallback);
    sendButton = ESPUI.addControl(Button, "Send CAN", "Send", ControlColor::Dark, Control::noParent, generalCallback);

    separator[0] = ESPUI.addControl(Separator, "Motor 0", "Motor 0", ControlColor::Dark, Control::noParent);
    brake[0] = ESPUI.addControl(Switcher, "Brake", "Brake", ControlColor::Dark, Control::noParent, generalCallback);
    freewheel[0] = ESPUI.addControl(Button, "Freewheel", "Freewheel", ControlColor::Dark, Control::noParent, generalCallback);
    throttle[0] = ESPUI.addControl(Slider, "Throttle", "0", ControlColor::Dark, Control::noParent, generalCallback);
    ESPUI.addControl(Min, "", "-100", None, throttle[0]);
    ESPUI.addControl(Max, "", "100", None, throttle[0]);

    separator[1] = ESPUI.addControl(Separator, "Motor 1", "Motor 1", ControlColor::Dark, Control::noParent);
    brake[1] = ESPUI.addControl(Switcher, "Brake", "Brake", ControlColor::Dark, Control::noParent, generalCallback);
    freewheel[1] = ESPUI.addControl(Button, "Freewheel", "Freewheel", ControlColor::Dark, Control::noParent, generalCallback);
    throttle[1] = ESPUI.addControl(Slider, "Throttle", "0", ControlColor::Dark, Control::noParent, generalCallback);
    ESPUI.addControl(Min, "", "-100", None, throttle[1]);
    ESPUI.addControl(Max, "", "100", None, throttle[1]);

    separator[2] = ESPUI.addControl(Separator, "Motor 2", "Motor 2", ControlColor::Dark, Control::noParent);
    brake[2] = ESPUI.addControl(Switcher, "Brake", "Brake", ControlColor::Dark, Control::noParent, generalCallback);
    freewheel[2] = ESPUI.addControl(Button, "Freewheel", "Freewheel", ControlColor::Dark, Control::noParent, generalCallback);
    throttle[2] = ESPUI.addControl(Slider, "Throttle", "0", ControlColor::Dark, Control::noParent, generalCallback);
    ESPUI.addControl(Min, "", "-100", None, throttle[2]);
    ESPUI.addControl(Max, "", "100", None, throttle[2]);

    separator[3] = ESPUI.addControl(Separator, "Motor 3", "Motor 3", ControlColor::Dark, Control::noParent);
    brake[3] = ESPUI.addControl(Switcher, "Brake", "Brake", ControlColor::Dark, Control::noParent, generalCallback);
    freewheel[3] = ESPUI.addControl(Button, "Freewheel", "Freewheel", ControlColor::Dark, Control::noParent, generalCallback);
    throttle[3] = ESPUI.addControl(Slider, "Throttle", "0", ControlColor::Dark, Control::noParent, generalCallback);
    ESPUI.addControl(Min, "", "-100", None, throttle[3]);
    ESPUI.addControl(Max, "", "100", None, throttle[3]);

    separator[4] = ESPUI.addControl(Separator, "Motor 4", "Motor 4", ControlColor::Dark, Control::noParent);
    brake[4] = ESPUI.addControl(Switcher, "Brake", "Brake", ControlColor::Dark, Control::noParent, generalCallback);
    freewheel[4] = ESPUI.addControl(Button, "Freewheel", "Freewheel", ControlColor::Dark, Control::noParent, generalCallback);
    throttle[4] = ESPUI.addControl(Slider, "Throttle", "0", ControlColor::Dark, Control::noParent, generalCallback);
    ESPUI.addControl(Min, "", "-100", None, throttle[4]);
    ESPUI.addControl(Max, "", "100", None, throttle[4]);

    separator[5] = ESPUI.addControl(Separator, "Motor 5", "Motor 5", ControlColor::Dark, Control::noParent);
    brake[5] = ESPUI.addControl(Switcher, "Brake", "Brake", ControlColor::Dark, Control::noParent, generalCallback);
    freewheel[5] = ESPUI.addControl(Button, "Freewheel", "Freewheel", ControlColor::Dark, Control::noParent, generalCallback);
    throttle[5] = ESPUI.addControl(Slider, "Throttle", "0", ControlColor::Dark, Control::noParent, generalCallback);
    ESPUI.addControl(Min, "", "-100", None, throttle[5]);
    ESPUI.addControl(Max, "", "100", None, throttle[5]);

    for(int i = 0; i<6; i++)
    {        
        motorInfo[i].BrakeKey = brake[i];
        motorInfo[i].ThrottleKey = throttle[i];
        motorInfo[i].FreewheelKey = freewheel[i];

        ESPUI.setPanelStyle(brake[i], smallCardStyle);
        ESPUI.setPanelStyle(freewheel[i], smallCardStyle);
        ESPUI.setPanelStyle(throttle[i], mediumCardStyle);
    }

    ESPUI.prepareFileSystem();
    ESPUI.beginLITTLEFS("ESPUI Control");

    // these files are used by browsers to auto config a connection.
    ESPUI.writeFile("/wpad.dat", " ");
    ESPUI.writeFile("/connecttest.txt", " ");

    startCan();
}

void loop(void)
{
    // try to parse packet
  int packetSize = mcp.parsePacket();

  if (packetSize > 0) {
    // received a packet
    // Serial.print("Received ");

    // if (mcp.packetExtended()) {
    // Serial.print("extended ");
    // }

    // if (mcp.packetRtr()) {
    // // Remote transmission request, packet contains no data
    // Serial.print("RTR ");
    // }

    // Serial.print("packet with id 0x");
    // Serial.println(mcp.packetId(), HEX);
    // if(mcp.packetId() != 536870911)
    //     Serial.println(mcp.packetId());

    if(mcp.packetId() == 0x24)
    {
        while (mcp.available()) {
            Serial.print((char)mcp.read());
        }
        Serial.println();
    }    

    // if (mcp.packetRtr()) {
    // Serial.print(" and requested length ");
    // Serial.println(mcp.packetDlc());
    // } else {
    // Serial.print(" and length ");
    // Serial.println(packetSize);

    // // only print packet data for non-RTR packets
    // while (mcp.available()) {
    //     Serial.print((char)mcp.read());
    // }
    // Serial.println();
    // }
  }
}

//Most elements in this test UI are assigned this generic callback which prints some
//basic information. Event types are defined in ESPUI.h
void generalCallback(Control *sender, int type) {
    if(sender->id == connectButton)
    {
        auto canConnected = startCan();
        Serial.print("CAN Connected: ");
        Serial.println(canConnected);
    }
    else if(sender->id == sendButton)
    {
        mcp.beginExtendedPacket(0x12);
        mcp.write('h');
        mcp.write('e');
        mcp.write('l');
        mcp.write('l');
        mcp.write('o');
        mcp.endPacket();
    }
    else
    {
        Serial.print("CB: id(");
        Serial.print(sender->id);
        Serial.print("), MotorInfo id(");
        Serial.print(FindID(sender->id));
        Serial.print(") Type(");
        Serial.print(type);
        Serial.print(") '");
        Serial.print(sender->label);
        Serial.print("' = ");
        Serial.println(sender->value);
    }
}

int FindID(int guid)
{
    for(int i = 0; i<6; i++)
    {
        if(motorInfo[i].BrakeKey == guid || motorInfo[i].FreewheelKey == guid || motorInfo[i].ThrottleKey == guid)
            return i;
    }
    return -1;
}

bool startCan()
{
    return mcp.begin(CAN_BAUDRATE);
}