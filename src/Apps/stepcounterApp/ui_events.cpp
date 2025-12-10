// SquareLine LVGL GENERATED FILE
// EDITOR VERSION: SquareLine Studio 1.2.1
// LVGL VERSION: 8.2.0
// PROJECT: stepcounterApp

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "ui.h"
#include "kernel/appHandler/appHandler.hpp"
#include "Kernel/Services/StepcounterService/StepcounterService.hpp"


//==============================================================================
// Variables
//------------------------------------------------------------------------------
static uint32_t *lastXdaysStepcountsData = nullptr;                     // store saved stepcounts. Static to be persistant
static lv_chart_series_t *lastXdaysSeries = nullptr;					// Make them static to be persistant

//==============================================================================
// Methods
//------------------------------------------------------------------------------

// Min function
uint32_t min(uint32_t *list, uint32_t count)
{
	// Failsafe if nothing to compare
	if(count == 0 || list == nullptr) return 0;

	// Max start value to compare
	uint32_t returnvalue = 0xffffffff;

	// Look for minimum
	for(uint32_t t=0;t<count;t++)
	{
		if(list[t] <= returnvalue)
		{
			returnvalue = list[t];
		}
	}

	return returnvalue;
}

// Max function
uint32_t max(uint32_t *list, uint32_t count)
{
	// Failsafe if nothing to compare
	if(count == 0 || list == nullptr) return 0;

	// maximized to compare
	uint32_t returnvalue = 0;

	// Look for maximum
	for(uint32_t t=0;t<count;t++)
	{
		if(list[t] >= returnvalue)
		{
			returnvalue = list[t];
		}
	}

	return returnvalue;
}

// Average function
uint32_t avg(uint32_t *list, uint32_t count, bool ignoreZeroValues = false)
{
	// Failsafe if nothing to compare
	if(count == 0 || list == nullptr) return 0;

	// maximized to compare
	uint32_t returnvalue = 0;

	// Sum up everything
	uint32_t trueCount = 0;
	for( uint32_t t=0; t < count; t++)
	{
		// Add values, ignore 0s if required
		if(!(ignoreZeroValues && (list[t]|0)==0))
		{
			returnvalue += list[t];
			trueCount++;
		}
	}

	// if ignore zero values, return corrected average. Else return "raw" average
	return ignoreZeroValues ? returnvalue / trueCount : returnvalue / count;
}

// Round to next 10s, 100s, 1000s, 10000s
// Round to 10: 467 -> 470
// Round to 100: 1256 -> 1300
// Round to 1000: 25489 -> 26000
// Round to 10000: 25489 -> 26000
uint32_t roundNearest(uint32_t steps, uint32_t rounder)
{   
    // Divide steps by rounder and add 1 to round up
    uint32_t temp = ((steps/rounder)+1);
    
    // No multiplicate back by rounder to get rounded value
    temp *= rounder;

    return temp;
}

// Button to close app
void buttonStepcounterCloseApp(lv_event_t * e)
{
	// Tell the apphandler, that I want to stop my app
	Kernel::AppHandlerClass::getInstance()->stopApp();
}

// Load days event from dropdown
void loadDaysFromDropdown(lv_event_t * e)
{
	// Get last selected amout of days to show
	char daysAsString[5] = {0};
	lv_dropdown_get_selected_str(ui_dropdownDays,&daysAsString[0],sizeof(daysAsString)/sizeof(char));
	
	// Parse selected daycount to number
	uint32_t daysToShow = 0;
	sscanf(&daysAsString[0], "%u", &daysToShow);

	// If pointer exists reallocate memory for stepcounts, else create if first
	if(lastXdaysStepcountsData != nullptr){lastXdaysStepcountsData = (uint32_t*)ps_realloc(lastXdaysStepcountsData, daysToShow*sizeof(uint32_t));}
	else {lastXdaysStepcountsData = (uint32_t*)ps_malloc(daysToShow*sizeof(uint32_t));}

	// If series is existent, delete old one
	if(lastXdaysSeries != nullptr)
	{
		// Does not delete external memory
		lv_chart_remove_series(ui_chartSteps,lastXdaysSeries);
	}

	// Load selected daycount from stepcounter and add as array
	Kernel::StepCounterServiceClass::getInstance()->getLastStepcountsByDayAscending(daysToShow, &lastXdaysStepcountsData[0]);

	// Add new series
	lastXdaysSeries = lv_chart_add_series(ui_chartSteps, lv_color_hex(0x337DB6),LV_CHART_AXIS_PRIMARY_Y);
	lv_chart_set_ext_y_array(ui_chartSteps, lastXdaysSeries, (lv_coord_t*)lastXdaysStepcountsData);
	lv_chart_set_point_count(ui_chartSteps, daysToShow);      // Set point count to display
	
	// Get min max and avg
	uint32_t minimum = min(&lastXdaysStepcountsData[0], daysToShow);
	uint32_t maximum = max(&lastXdaysStepcountsData[0], daysToShow);
	uint32_t average = avg(&lastXdaysStepcountsData[0], daysToShow, true);

	// Set range in Y axis, round to nearest
	uint32_t roundedYAxis = roundNearest(maximum, 1000);
	// Calculate from the rounded thousends the next to 5000, 10000, 15000, ... and set the roundedYAxis value so
	roundedYAxis += (5 - ((roundedYAxis / 1000) % 5)) * 1000;
	lv_chart_set_range(ui_chartSteps, LV_CHART_AXIS_PRIMARY_Y, 0, roundedYAxis);

	// Set correct x axis ticks
    lv_chart_set_axis_tick(ui_chartSteps, LV_CHART_AXIS_PRIMARY_X, 3, 1, daysToShow, 1, false, 50);

	// Set labels with info
	lv_label_set_text_fmt(ui_labelMin,"Min: #00ff00 %u#", minimum);
	lv_label_set_text_fmt(ui_labelMax,"Max: #00ff00 %u#", maximum);
	lv_label_set_text_fmt(ui_labelAverage,"Avg: #00ff00 %u#", average);
}

// Screen unload event
void unloadAppEvent(lv_event_t * e)
{
	// After screen is unloaded, reset pointer, that it can be used in next app start
	lastXdaysSeries = nullptr;

	// If stepcounter data is available, free it
	if(lastXdaysStepcountsData)
	{
		free(lastXdaysStepcountsData);
		lastXdaysStepcountsData = nullptr;
	}
}