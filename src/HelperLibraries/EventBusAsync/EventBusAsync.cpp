//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of EventBusAsync
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 10.09.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#include "EventBusAsync.hpp"


EventBusAsync::EventBusAsync(String description)
{
  _description = description;
  
  for(uint32_t i=0; i < EVENT_BUS_MAX_PUBLISH_QUEUE; i++)
  {
    _dataToPublish[i].data = nullptr;
    _dataToPublish[i].sizeOfData = 0;
    _dataToPublish[i].isInitialized = false;
    _dataToPublish[i].isUsed = false;
  }

  for(uint32_t g=0; g < EVENT_BUS_MAX_CONSUMERS; g++)
  {
    _consumerCallback[g] = nullptr;
  }

  vSemaphoreCreateBinary(_publishMutex);

  xTaskCreatePinnedToCore(this->consumeTask, _description.c_str(), 3072, this, 1, &_consumeTaskhandle, tskNO_AFFINITY);
}


EventBusAsync::~EventBusAsync(void)
{
  vTaskDelete(_consumeTaskhandle);

  for(uint32_t publishDataEntry=0; publishDataEntry < EVENT_BUS_MAX_PUBLISH_QUEUE; publishDataEntry++)
  {
    if(_dataToPublish[publishDataEntry].data)
    {
      free(_dataToPublish[publishDataEntry].data);
      _dataToPublish[publishDataEntry].data = nullptr;  
    }
  }
}


void EventBusAsync::consumeTask(void * parameter)
{
  EventBusAsync *lThis = (EventBusAsync*) parameter;

  while(true)
  {
    #ifdef EVENT_BUS_DEBUG
      EVENT_BUS_LOG("Event Bus: Stack has %u bytes left", uxTaskGetStackHighWaterMark(NULL));
      EVENT_BUS_FLUSH();
    #endif

    for(uint32_t queueId=0; queueId < EVENT_BUS_MAX_PUBLISH_QUEUE; queueId++)
    {
        if(!lThis->_dataToPublish[queueId].isUsed)
          { continue; }
        
        lThis->_consumersServed = 0;
        
        for(uint32_t consumerId=0; consumerId < EVENT_BUS_MAX_CONSUMERS; consumerId++)
        {
          if(lThis->_consumerCallback[consumerId] != nullptr && lThis->_dataToPublish[queueId].isUsed)
          {
            lThis->_consumerCallback[consumerId](lThis->_dataToPublish[queueId].data, lThis->_dataToPublish[queueId].sizeOfData);
            lThis->_consumersServed++;
          }
        }

        lThis->_dataToPublish[queueId].isUsed = false;

        if(Serial)
          { EVENT_BUS_LOG("%s: Served %u consumers with data form queueId %u", lThis->_description.c_str(), lThis->_consumersServed, queueId); }
    }

    vTaskDelay(1 / portTICK_PERIOD_MS);
    vTaskSuspend(NULL);
  }
}


bool EventBusAsync::publish(void *data, uint32_t sizeOfData)
{
  if(xSemaphoreTake(_publishMutex, portMAX_DELAY) == pdFALSE)
    { return false; }
    
  if(sizeOfData > EVENT_BUS_DATA_SIZE_IN_BYTES)
    { return false; }

  for(uint32_t entryId=0; entryId < EVENT_BUS_MAX_PUBLISH_QUEUE; entryId++)
  {
    publishDataStruct *currentEntry = &_dataToPublish[entryId];

    if(!currentEntry->isInitialized)
    {
      if(!InitializePublishQueueEntry(currentEntry))
        { return false; }
      EVENT_BUS_LOG("%s: ps_malloc needed buffer for queue position %u", _description.c_str(), entryId);
    }

    if(!currentEntry->isUsed)
    {
      CopyDataIntoPublishQueueEntry(currentEntry, data, sizeOfData);
      xSemaphoreGive(_publishMutex);
      EVENT_BUS_LOG("%s: Copied data in queue with position %u", _description.c_str(), entryId);
      vTaskResume(_consumeTaskhandle);
      return true;
    }
  }

  xSemaphoreGive(_publishMutex);
  return false;
}


bool EventBusAsync::InitializePublishQueueEntry(publishDataStruct *entry)
{
  #ifdef EVENT_BUS_USE_PS_RAM
    entry->data = ps_malloc(EVENT_BUS_DATA_SIZE_IN_BYTES);
  #else
    entry->data = malloc(EVENT_BUS_DATA_SIZE_IN_BYTES);
  #endif
  
  if(entry->data == nullptr)
    { return false; }  
  entry->isInitialized = true;
  return true;
}


void EventBusAsync::CopyDataIntoPublishQueueEntry(publishDataStruct *entry, void *data, uint32_t sizeOfData)
{
  // Delete old stuff, that was in that memory space
  memset(entry->data, 0, EVENT_BUS_DATA_SIZE_IN_BYTES);

  if(sizeOfData > EVENT_BUS_DATA_SIZE_IN_BYTES)
    { sizeOfData = EVENT_BUS_DATA_SIZE_IN_BYTES; } 

  memcpy(entry->data, data, sizeOfData);
  entry->sizeOfData = sizeOfData;
  entry->isUsed = true;
}


bool EventBusAsync::registerConsumerCallback(void (*callback)(void *data, uint32_t sizeOfData))
{
  for(uint32_t g=0; g < EVENT_BUS_MAX_CONSUMERS; g++)
  {
    if(_consumerCallback[g] == nullptr)
    {
      _consumerCallback[g] = callback;
      return true;
    }
  }
  return false;
}


bool EventBusAsync::deleteConsumerCallback(void (*callback)(void *data, uint32_t sizeOfData))
{
  for(uint32_t g=0; g < EVENT_BUS_MAX_CONSUMERS; g++)
  {
    if(_consumerCallback[g] == callback)
    {
      _consumerCallback[g] = nullptr;
      return true;
    }
  }
  return false;
}