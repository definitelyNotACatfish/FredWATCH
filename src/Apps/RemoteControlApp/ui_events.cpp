// SquareLine LVGL GENERATED FILE
// EDITOR VERSION: SquareLine Studio 1.2.0
// LVGL VERSION: 8.2.0
// PROJECT: irRemoteControl


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "ui.h"
#include "WiFiClient.h"
#include "kernel/appHandler/appHandler.hpp"
#include <base64.h>
#include "samsungIrCodes.hpp"
#include "apps/RemoteControlApp/RemoteControlApp.hpp"


//==============================================================================
// Variables
//------------------------------------------------------------------------------
WiFiClient _tvRemoteClient;


//==============================================================================
// Methods
//------------------------------------------------------------------------------
void buttonCloseRemoteControl(lv_event_t * e)
{
	// Tell the apphandler, that I want to stop my app
	Kernel::AppHandlerClass::getInstance()->stopApp();
}


void pushButtonWifi(String button)
{
	// If wifi not connected stop here
	if(!HalTWatch::getInstance()->wifi->isConnected())
		{ return; }

	// Variable
	String ip = RemoteControlClass::getInstance()->getRemoteTvAddress();									// Destination TV
    String remoteName = "RemoteTvApp";																		// Displayed remote name on TV

	// Constants
	String myIpEncoded = base64::encode(HalTWatch::getInstance()->wifi->localIP().toString());				//"192.168.178.76"
	uint32_t myIpEncodedLength = myIpEncoded.length();
	String myMacEncoded = base64::encode(HalTWatch::getInstance()->wifi->macAddress());						//"00-11-32-4A-10-ED";
	uint32_t myMacEncodedLength = myMacEncoded.length();
	String appString = "iphone..iapp.samsung";																// App string is fixed
	uint32_t appStringLength = appString.length();
	String remoteNameEncoded = base64::encode(remoteName);													// Encoded remote name in base64
	uint32_t remoteNameEncodedLength = remoteNameEncoded.length();


	_tvRemoteClient.setNoDelay(true);
	if(!_tvRemoteClient.connect(ip.c_str(), 55000))
	{
		REMOTE_CONTROL_LOG("TV Remote App: WIFI connect failed");
		return;
	}

	// Create start of part 1 frame
	char firstPart[200] = {0};
	firstPart[0] = 0x64;
	firstPart[1] = 0;
	firstPart[2] = myIpEncodedLength;
	firstPart[3] = 0;
	memcpy(&firstPart[4],myIpEncoded.c_str(),myIpEncodedLength);
	firstPart[5+myIpEncodedLength-1] = myMacEncodedLength;
	firstPart[6+myIpEncodedLength-1] = 0;
	memcpy(&firstPart[7+myIpEncodedLength-1],myMacEncoded.c_str(),myMacEncodedLength);
	
	uint32_t index = 7+myIpEncodedLength-1 + myMacEncodedLength-1;
	firstPart[index + 1] = remoteNameEncodedLength;
	firstPart[index + 2] = 0;
	memcpy(&firstPart[index + 3],remoteNameEncoded.c_str(),remoteNameEncodedLength);

	// + 2 only because, at 3 starts remoteNameEncoded and its included in remoteNameEncodedLength. +1 because we want the length not the index
	uint32_t lengthFirstPart = index + 2 + remoteNameEncodedLength + 1;

	char part1[200] = {0};
	part1[0] = 0;
	part1[1] = appStringLength;
	part1[2] = 0;
	memcpy(&part1[3],appString.c_str(),appStringLength);
	part1[4+appStringLength-1] = lengthFirstPart;
	part1[5+appStringLength-1] = 0;
	memcpy(&part1[6+appStringLength-1],&firstPart[0],lengthFirstPart);

	// Calc total length of part1
	uint32_t lengthPart1 = 6 + appStringLength - 1 + lengthFirstPart;
	



	char messagePart2[2] = {0xc8,0x00};
	char part2[200] = {0};
	part2[0] = 0;
	part2[1] = appStringLength;
	part2[2] = 0;
	memcpy(&part2[3],appString.c_str(),appStringLength);
	part2[4 + appStringLength - 1] = 2;
	part2[5 + appStringLength - 1] = 0;
	memcpy(&part2[6 + appStringLength-1],messagePart2,2);

	uint32_t part2Length = 6 + appStringLength - 1 + 2;



	// Build key frame part
	String keyBase64 = base64::encode(button);
	uint32_t keyBase64Length = keyBase64.length();

	char keyString[50] = {0};
	keyString[0] = 0;
	keyString[1] = 0;
	keyString[2] = 0;
	keyString[3] = keyBase64Length;
	keyString[4] = 0;
	memcpy(&keyString[5],keyBase64.c_str(),keyBase64Length);
	uint32_t lenghtKeyString = 5 + keyBase64Length;

	char finalMessage[200] = {0};
	finalMessage[0] = 0;
	finalMessage[1] = appStringLength;
	finalMessage[2] = 0;
	memcpy(&finalMessage[3],appString.c_str(),appStringLength);
	finalMessage[4 + appStringLength-1] = lenghtKeyString;		// -1 because strlen starts at 1 not at 0. Fixes index offset
	finalMessage[5 + appStringLength-1] = 0;					// -1 because strlen starts at 1 not at 0. Fixes index offset
	memcpy(&finalMessage[6 + appStringLength - 1], keyString, lenghtKeyString);

	// Calc final frame length
	uint32_t finalMessageLength = 4 + appStringLength + 1 + lenghtKeyString;

	// Send everything
	_tvRemoteClient.write(&part1[0], lengthPart1);
	_tvRemoteClient.write(&part2[0], part2Length);
	_tvRemoteClient.write(finalMessage, finalMessageLength);
	_tvRemoteClient.flush();

	// Close connection
	if(_tvRemoteClient.connected())
		{ _tvRemoteClient.stop(); }
}

void pushButton(uint32_t button)
{
	HalTWatch::getInstance()->irDiode->sendSAMSUNG(button);
	HalTWatch::getInstance()->vibrate(HAL_PATTERN_SOFT_FUZZ_60);
}

void buttonOne(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_ONE);		// Button 1

	pushButtonWifi("KEY_1");
}

void buttonTwo(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_TWO);		// Button 2

	pushButtonWifi("KEY_2");
}

void buttonThree(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_THREE);		// Button 3

	pushButtonWifi("KEY_3");
}

void buttonFour(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_FOUR);		// Button 4

	pushButtonWifi("KEY_4");
}

void buttonFive(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_FIVE);		// Button 5

	pushButtonWifi("KEY_5");
}

void buttonSix(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_SIX);		// Button 6

	pushButtonWifi("KEY_6");
}

void buttonSeven(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_SEVEN);		// Button 7

	pushButtonWifi("KEY_7");
}

void buttonEight(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_EIGHT);		// Button 8

	pushButtonWifi("KEY_8");
}

void buttonNine(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_NINE);		// Button 9

	pushButtonWifi("KEY_9");
}

void buttonZero(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_ZERO);		// Button 0

	pushButtonWifi("KEY_0");
}

void buttonMute(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_MUTE);		// Button mute

	pushButtonWifi("KEY_MUTE");
}

void buttonVolUp(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_VOL_PLUS);		// Button vol plus

	pushButtonWifi("KEY_VOLUP");
}

void buttonVolDown(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_VOL_MINUS);		// Button vol down

	pushButtonWifi("KEY_DOWN");
}

void buttonChPlus(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_CH_PLUS);		// Button  channel up

	pushButtonWifi("KEY_CHUP");
}

void buttonChMinus(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_CH_MINUs);		// Button channel down

	pushButtonWifi("KEY_CHDOWN");
}

void buttonInfo(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_INFO);		// Button

	pushButtonWifi("KEY_INFO");
}

void buttonUp(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_UP);		// Button 

	pushButtonWifi("KEY_UP");
}

void buttonDown(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_DOWN);		// Button 

	pushButtonWifi("KEY_DOWN");
}

void buttonLeft(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_LEFT);		// Button 

	pushButtonWifi("KEY_LEFT");
}

void buttonRight(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_RIGHT);		// Button 

	pushButtonWifi("KEY_RIGHT");
}

void buttonEnter(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_ENTER);		// Button 

	pushButtonWifi("KEY_ENTER");
}

void buttonExit(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_EXIT);		// Button 

	pushButtonWifi("KEY_EXIT");
}

void buttonReturn(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_RETURN);		// Button 

	pushButtonWifi("KEY_RETURN");
}

void buttonTools(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_TOOLS);		// Button 

	pushButtonWifi("KEY_TOOLS");
}

void buttonMenu(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_MENU);		// Button 

	pushButtonWifi("KEY_MENU");
}

void buttonGuide(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_GUIDE);		// Button 

	pushButtonWifi("KEY_GUIDE");
}

void buttoChList(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_CH_LIST);		// Button 

	pushButtonWifi("KEY_CH_LIST");
}

void buttonTeletext(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_TELETEXT);		// Button 

	//FIXME: Teletext button code is unknown
	pushButtonWifi("KEY_TELE");	
}

void buttonPreCh(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_PRE_CH);		// Button 

	pushButtonWifi("KEY_PRECH");
}

void buttonSource(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_SOURCE);		// Button 

	pushButtonWifi("KEY_SOURCE");
}

void buttonPower(lv_event_t * e)
{
	pushButton(SAMSUNG_BUTTON_POWER);		// TV on/off

	pushButtonWifi("KEY_POWEROFF");
}

void TriggerUpnpScan(lv_event_t * e)
{
	RemoteControlClass::getInstance()->triggerSsdpScan();
}

void SelectTv(lv_event_t * e)
{
	char foundTv[514];
  	lv_dropdown_get_selected_str(ui_foundTvsDropdown, foundTv, sizeof(foundTv));
	if(strlen(foundTv) == 0) { return; }
	
	char *addressEnd = strstr(foundTv, " - ");
	*addressEnd = 0;

	RemoteControlClass::getInstance()->updateRemoteTvAddress(String(foundTv));
}
