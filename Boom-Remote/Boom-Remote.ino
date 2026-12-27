/////////////////////////////////////////////////////
//    Camera Control Arduino Script                //
/////////////////////////////////////////////////////
//
//  Author:
//  Matthew P. Visnovsky
//
//
#include <HardwareSerial.h>
#include <BetterJoystick.h>
HardwareSerial hwSerial(1); // for UART1, leaves standard UART0 alone for debug output via USB/serial bridge

// -----------------------PINS------------------------- //
#define CAMERA_TX 33// Serial TO camera (UART_RX)
#define CAMERA_RX 32// Serial FROM camera (UART_TX)

// -----------------------GLOBAL VARIABLES------------------------- //

// Structures //
Joystick joystick(25, 26, 27);

int xPos;
int lastxPos;
int yPos;
int lastyPos;
int zPos;
int lastzPos;

//Time variables
unsigned long currentTime;  //Initialize master clock as global variable.

const int BUFFER_SIZE = 8;

// Camera Commands //
/*  See https://github.com/Aeronavics/ValleyForge/wiki/Research-Sony-Multi-Interface-Research
    for full list of camera commands and the Sony Multi-Terminal protocol */
const char handshakeCamera[BUFFER_SIZE] = "%000*";// Received from camera to initiate handshake
const char handshakeResponse[BUFFER_SIZE] = "&00080*";// Handshake response from Arduino
const char stopZoom[BUFFER_SIZE] = "#7590*";// Finish zoom command
const char stopFocus[BUFFER_SIZE] = "#7210*";// Finish focus command
const char focus[BUFFER_SIZE] = "#7200*";// Finish focus command
const char zoomIn[8][BUFFER_SIZE] = {// Zoom In commands, speeds 1 - 8
	{"#7410*"},
	{"#7420*"},
	{"#7430*"},
	{"#7440*"},
	{"#7450*"},
	{"#7460*"},
	{"#7470*"},
	{"#7480*"}
};
const char zoomOut[8][BUFFER_SIZE] = {// Zoom Out commands, speeds 1 - 8
	{"#7510*"},
	{"#7520*"},
	{"#7530*"},
	{"#7540*"},
	{"#7550*"},
	{"#7560*"},
	{"#7570*"},
	{"#7580*"}
};




// Camera Serial Function //
// Note: This function reads serial data received from the camera and stores it
//       as an integer in the global variable SerialInt.
char * CameraSerial() {// Change to int if want to return integer
  static char SerialChar[BUFFER_SIZE];// Declare volatile variable
  if(hwSerial.available()){
    SerialChar[0] = '\0';// Clear return variable
    int i = 0;
    while(hwSerial.available()){
      SerialChar[i] = hwSerial.read();
      i++;
    }
    SerialChar[i] = '\0';// Terminate string with null char
  }
  Serial.println("Received from camera: " + String(SerialChar));
	return SerialChar;
}




// Camera Handshake Check Function //
bool isHandshake(char * SerialChar) {
	bool handshakeCheck = false;
  if ( !strcmp(SerialChar,handshakeCamera) ) {
    handshakeCheck = true;
  } else {
    handshakeCheck = false;
  }

  Serial.print(F("SerialChar= '")); Serial.print(SerialChar);
  Serial.print(F("', handshakeCamera= '"));  Serial.print(handshakeCamera);
  Serial.println(F("'"));

  return handshakeCheck;
}




// Camera Send Serial Command Function //
bool sendCommand(const char * command) {

  // Volatile vars
  bool commandSent = false;
  static char * ResponseChars;// Declare volatile variable to store response

  // Send the command
  hwSerial.write(command);

  // Listen for the reply
  unsigned long pastTime = currentTime; // Save the current time
  int timeout = 100;
  while( currentTime - pastTime <= timeout && !hwSerial.available() ){
    currentTime = millis();
    if(currentTime - pastTime > timeout) {
      Serial.println("Timed out.");
      return commandSent = false;// Return check & break out of function.
    }
    //Serial.println("Past time: " + String(pastTime) + " Current time: " + String(currentTime) +  " Current-Past: " + String(currentTime-pastTime));
  }
  ResponseChars = CameraSerial();// Get the response & store it

  // Validate response per Sony Multi protocol
  char echo[BUFFER_SIZE] = "\0";
  strcpy(echo, command);// Copy const char* to char
  echo[0] = '$';// Replace first bit with response bit per Sony Multi protocol
  echo[5] = '0';
  echo[6] = '*';
  if ( !strcmp(ResponseChars,echo) ) {
    echo[0] = '&';// Replace first bit with echo response bit per Sony Multi protocol
    hwSerial.write(echo);
    Serial.println("Command sucessfully sent.");
    return commandSent = true;
  }
  else if ( ResponseChars[5] == '2' ) {
    Serial.println("Command not recognized.");
    return commandSent = false;
  }
  /*Serial.print(F("ResponseChars= '")); Serial.print(ResponseChars);
  Serial.print(F("', echo= '"));  Serial.print(echo);
  Serial.println(F("'"));*/
  return commandSent;
}




void setup() {

	Serial.write("Booting...");
	Serial.begin(9600);// Initialize local serial monitor

  pinMode(CAMERA_TX, INPUT);// From camera
  pinMode(CAMERA_RX, OUTPUT);// To camera
  hwSerial.begin(9600, SERIAL_8E1, CAMERA_TX, CAMERA_RX, false);// Initialize camera serial interface 9600 8E1 Inverted

  delay(1000);// Safety delay

}




void loop() {

  ////////////// Perpetually Updating ///////////////
  currentTime = millis(); // Update the master clock

  ////////////// Joystick ///////////////
  xPos = joystick.x(-7,9);
  yPos = joystick.y(-8,8);
  zPos = joystick.isPressed(); // 0: not pressed, 1: pressed

	////////////// Serial Comms ///////////////
	if (hwSerial.available()) {  // Received data from camera
    if (isHandshake( CameraSerial() )) {
			hwSerial.write(handshakeResponse);// Send handshake
			Serial.println("Sent handshake.");// [for debugging]
		}
  }

  ////////////// Commands ///////////////
	if (lastzPos != zPos) {// if zPos changes
    if (zPos) {
      bool sent = sendCommand(focus);
      if (sent)  { Serial.println("Done focusing."); }
      if (!sent) { Serial.println("Focus command failed."); }
    }
    lastzPos = zPos;
	}
  if (lastxPos != xPos) {// if xPos changes
    if (xPos > 0) {// Zoom in
      bool sent = sendCommand(zoomIn[abs(xPos)-1]);
      if (sent)  { Serial.println("Zoomed in " + String(xPos)); }
      if (!sent) { Serial.println("Zoom in " + String(xPos) + " command failed."); }
    }
    if (xPos < 0) {// Zoom out
      bool sent = sendCommand(zoomOut[abs(xPos)-1]);
      if (sent)  { Serial.println("Zoomed out " + String(xPos)); }
      if (!sent) { Serial.println("Zoom out " + String(xPos) + " command failed."); }
    }
    if (xPos == 0) {// Stop
      bool sent = sendCommand(stopZoom);
      if (sent)  { Serial.println("Stopped zooming"); }
      if (!sent) { Serial.println("Stop zoom command failed."); }
    }
    lastxPos = xPos;
  }

}
