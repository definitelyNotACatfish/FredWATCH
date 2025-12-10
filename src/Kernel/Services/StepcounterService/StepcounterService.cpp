//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of StepCounterServiceClass
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Thursday November 3rd 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "StepCounterService.hpp"
#include "ArduinoJson.h"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::StepCounterServiceClass *Kernel::StepCounterServiceClass::_instance = 0;
uint32_t Kernel::StepCounterServiceClass::_lastDayServiceHasRun = 0;


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::StepCounterServiceClass::StepCounterServiceClass()
{
  registerService(Kernel::StepCounterServiceClass::loop,(char*)"Stepcounter Service");
}

Kernel::StepCounterServiceClass::~StepCounterServiceClass()
{
  unregisterService();
  STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Unregistered");
}


//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::StepCounterServiceClass::begin(void)
{
  JsonLoader stepcounterServiceJsonLoader;
  DynamicJsonDocument config(STEPCOUNTER_SERVICE_JSON_SIZE);

  // Save last day to avoid loop at boot
  _lastDayServiceHasRun = HalTWatch::getInstance()->currentRtcTimestamp.day();

  if(!stepcounterServiceJsonLoader.load(STEPCOUNTER_SERVICE_JSON,config)) 
  {
    STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Could not load JSON file to read weight, height and step length");
    return;                        
  }

  _personStepLengthCm = config["stepLengthCm"] | 0.0;
  _personWeightKg = config["weightKg"] | 0.0;
  _personHeightCm = config["heightCm"] | 0.0;

  stepcounterServiceJsonLoader.unload();
  
  STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Begin stepcounter. Height %3.2f cm, weight %3.2f kg, step length %3.2f cm", 
                _personHeightCm, 
                _personWeightKg, 
                _personStepLengthCm);

  _currentDayStepCount = readCounterFromMemory();

  if(checkAndSaveIfAccelCounterIsAsyncWithMemoryCounter())
  {
    _lastStepCountIfAccelCounterIsAsync = _currentDayStepCount;
  }
}

void Kernel::StepCounterServiceClass::loop(void)
{
  static uint32_t oldSecond = 0;

  if(HalTWatch::getInstance()->currentRtcTimestamp.second() != oldSecond)
  {
    oldSecond = HalTWatch::getInstance()->currentRtcTimestamp.second();

    Kernel::StepCounterServiceClass::getInstance()->updateCurrentDayStepCounter();

    // STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Steps %u, distance %2.3f km, burned calories %5.2f kcal", 
    //                   Kernel::StepCounterServiceClass::getInstance()->getCurrentDayStepCounter(), 
    //                   Kernel::StepCounterServiceClass::getInstance()->getCurrentDayWalkedDistanceKm(), 
    //                   Kernel::StepCounterServiceClass::getInstance()->getCurrentDayCaloriesInKcal());
  }


  if(HalTWatch::getInstance()->currentRtcTimestamp.day() != _lastDayServiceHasRun)
  {
    _lastDayServiceHasRun = HalTWatch::getInstance()->currentRtcTimestamp.day();

    JsonLoader stepcounterServiceJsonLoader;
    DynamicJsonDocument config(STEPCOUNTER_SERVICE_JSON_SIZE);
        
    if(!stepcounterServiceJsonLoader.load(STEPCOUNTER_SERVICE_JSON, config)) 
    {
      STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Could not load JSON file to save steps to statistic");
      return;                        
    }

    if(!config.containsKey("lastWriteTimestampStart2000"))
    {
      STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Key \"lastWriteTimestampStart2000\" not existing, creating it");
      config.add("lastWriteTimestampStart2000");
    }

    DateTime lastWriteAttemp((config["lastWriteTimestampStart2000"]|0)+SECONDS_FROM_1970_TO_2000);

    if(lastWriteAttemp < HalTWatch::getInstance()->currentRtcTimestamp)
    {
      config["lastWriteTimestampStart2000"] = HalTWatch::getInstance()->currentRtcTimestamp.secondstime();

      char date[10];
      DateTime tmpDate(HalTWatch::getInstance()->currentRtcTimestamp.secondstime() + SECONDS_FROM_1970_TO_2000 - 86400);
      sprintf(&date[0],"%02u_%02u_",tmpDate.day(),tmpDate.month());

      char dateTime[20]="hh:mm:ss DD.MM.YYYY";
      tmpDate.toString(dateTime);
      STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Calc date for entry: %s", &dateTime[0]);

      if(!config.containsKey(date))
      {
        STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Key \"%s\" not existing, creating it", date);
        config.add(&date[0]);
      }
      
      uint32_t steps = Kernel::StepCounterServiceClass::getInstance()->getCurrentDayStepCounter();
      config[date] = steps;
      STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Saved attribute \"%s\" with stepcount %u to statistic file",date,steps);

      Kernel::StepCounterServiceClass::getInstance()->resetCurrentDayStepCounter();
    }
    else
    {
      char dateTime[20]="hh:mm:ss DD.MM.YYYY";
      HalTWatch::getInstance()->currentRtcTimestamp.toString(dateTime);
      STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Write for date %s already happend in the past, it seems that the system clock has changed",dateTime);
    }

    stepcounterServiceJsonLoader.save(config);
    stepcounterServiceJsonLoader.unload();
  }
}

float Kernel::StepCounterServiceClass::getCurrentDayCaloriesInKcal(void)
{
  // See https://fitness.stackexchange.com/questions/25472/how-to-calculate-calorie-from-pedometer
  // Don't understand what the walking factor is
  double walkingFactor = 0.57 / (double)1.609344;  // walking factor 0.57 was for miles, so I convert it to km (1,609344 = miles/km)
  double CaloriesBurnedPerKm;              // Burned calories per km
  double stepCountPerKm;                   // Step count per km
  double conversationFactor;               // Converversion factor to get calories burned per step

  CaloriesBurnedPerKm = walkingFactor * (_personWeightKg * 2.2);       // Formula is untouched from forum, seems like MET formula?
  stepCountPerKm = (100000) / _personStepLengthCm;                     // Calculate steps per km. 100000cm
  conversationFactor = CaloriesBurnedPerKm / stepCountPerKm;    // Calc burned calories per step

  return _currentDayStepCount * conversationFactor;                  // Stepcount * calories per step = burned calories
}

bool Kernel::StepCounterServiceClass::resetCurrentDayStepCounter(void)
{
  _currentDayStepCount = 0;
  _accelCounterAsyncWithMemoryCounter = false;
  HalTWatch::getInstance()->accel.resetStepCounter();
  writeCounterIntoMemory(0);

  STEPCOUNTER_SERVICE_LOG("Stepcounter: Reset stepcounter in accel and memory");
  return true;
}

bool Kernel::StepCounterServiceClass::updateCurrentDayStepCounter(void)
{
  if(_accelCounterAsyncWithMemoryCounter)
  {
    _currentDayStepCount = _lastStepCountIfAccelCounterIsAsync + HalTWatch::getInstance()->accel.getCounter();
  }
  else
  {
    _currentDayStepCount = HalTWatch::getInstance()->accel.getCounter();
  }

  writeCounterIntoMemory(_currentDayStepCount);

  //STEPCOUNTER_SERVICE_LOG("Stepcounter: Updated step counter %u", _currentDayStepCount);
  return true;
}

bool Kernel::StepCounterServiceClass::setCurrentDayStepCounter(uint32_t value)
{
  HalTWatch::getInstance()->accel.resetStepCounter();
  _accelCounterAsyncWithMemoryCounter = true;
  _lastStepCountIfAccelCounterIsAsync = value;

  _currentDayStepCount = value;
  writeCounterIntoMemory(_currentDayStepCount);

  STEPCOUNTER_SERVICE_LOG("Stepcounter: Set step counter manually to %u", _currentDayStepCount);
  return true;
}

bool Kernel::StepCounterServiceClass::getLastStepcountsByDayAscending(uint32_t days, uint32_t *resultArray)
{
  JsonLoader stepcounterServiceJsonLoader;
  DynamicJsonDocument config(STEPCOUNTER_SERVICE_JSON_SIZE);

  if(days == 0 || resultArray == nullptr)
  {
    STEPCOUNTER_SERVICE_LOG("Stepcounter Service: No days or data pointer to return");
    return false;
  }

  if(!stepcounterServiceJsonLoader.load(STEPCOUNTER_SERVICE_JSON, config))
  {
    STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Could not load JSON file to load x days");
    return false;                        
  }

  STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Read %u days of stepcounts", days);

  // Create start date by substracting x days. Today is not counted
  DateTime startDate((HalTWatch::getInstance()->currentRtcTimestamp.secondstime()+SECONDS_FROM_1970_TO_2000)-(days*86400));

  for(uint32_t day=0; day < days; day++, resultArray++, startDate = startDate + 86400)
  {
    char date[10];
    sprintf(&date[0],"%02u_%02u_",startDate.day(),startDate.month());    
    *resultArray = config[date] | 0;
    //STEPCOUNTER_SERVICE_LOG("Stepcounter Service: Found day %s with value %u", date, *resultArray);
  }

  stepcounterServiceJsonLoader.unload();

  return true;  
}

bool Kernel::StepCounterServiceClass::checkAndSaveIfAccelCounterIsAsyncWithMemoryCounter(void)
{
  _accelCounterAsyncWithMemoryCounter = _currentDayStepCount > HalTWatch::getInstance()->accel.getCounter();
  return _accelCounterAsyncWithMemoryCounter;
}

bool Kernel::StepCounterServiceClass::writeCounterIntoMemory(uint32_t counter)
{
  uintToChar uintToCharUnion;
  uintToCharUnion.uinteger = counter;

  HalTWatch::getInstance()->power.writeBufferRegister(AXP202_DATA_BUFFER1,uintToCharUnion.arr[0]);
  HalTWatch::getInstance()->power.writeBufferRegister(AXP202_DATA_BUFFER2,uintToCharUnion.arr[1]);
  HalTWatch::getInstance()->power.writeBufferRegister(AXP202_DATA_BUFFER3,uintToCharUnion.arr[2]);
  HalTWatch::getInstance()->power.writeBufferRegister(AXP202_DATA_BUFFER4,uintToCharUnion.arr[3]);
  return true;
}

uint32_t Kernel::StepCounterServiceClass::readCounterFromMemory()
{
  uintToChar uintToCharUnion;

  uintToCharUnion.arr[0] = HalTWatch::getInstance()->power.readBufferRegister(AXP202_DATA_BUFFER1);
  uintToCharUnion.arr[1] = HalTWatch::getInstance()->power.readBufferRegister(AXP202_DATA_BUFFER2);
  uintToCharUnion.arr[2] = HalTWatch::getInstance()->power.readBufferRegister(AXP202_DATA_BUFFER3);
  uintToCharUnion.arr[3] = HalTWatch::getInstance()->power.readBufferRegister(AXP202_DATA_BUFFER4);

  return uintToCharUnion.uinteger;
}