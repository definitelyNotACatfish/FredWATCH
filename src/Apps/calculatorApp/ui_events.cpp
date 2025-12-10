// SquareLine LVGL GENERATED FILE
// EDITOR VERSION: SquareLine Studio 1.2.0
// LVGL VERSION: 8.2.0
// PROJECT: SquareLine_Project

// Includes
#include "ui.h"
#include "kernel/appHandler/appHandler.hpp"
#include <string>
#include <math.h>


// Globals
std::string resultOrInputString = "";
long double lastInput = (long double)0.0;
bool lastInputSaved = false;
bool clearResultInputOnNextInput = false;
enum opearations {NoOperation, Addition, Subsctraction, Multiply, Division, SquareRoot};
uint8_t currentOperation = NoOperation;


// Functions
void filterLastZerosAndDotInResultOrInputString()
{
	for(uint32_t i = (resultOrInputString.length()-1); i > 0; i--)
	{
		if(resultOrInputString[i] != '0' ||
		   resultOrInputString[i] == '.')
			{ break; }
		
		resultOrInputString.erase(i, 1);
	}
	if(resultOrInputString.back() == '.')
	{
		resultOrInputString.erase(resultOrInputString.length()-1);
	}
}

void applyFiltersAndUpdateLabel(bool filterDotAndTailingZeros = false)
{
	if(filterDotAndTailingZeros)
		{ filterLastZerosAndDotInResultOrInputString(); }
	lv_label_set_text(ui_LabelResult, (const char*) resultOrInputString.c_str());
}

void updateResultInputLabel(long double resultOrInput, bool filterDotAndTailingZeros = false)
{
	char tmp[30] = {0};
	snprintf(tmp, sizeof(tmp)-1, "%9.10Lf", resultOrInput);
	resultOrInputString = tmp;

	applyFiltersAndUpdateLabel(filterDotAndTailingZeros);
}

void updateResultInputLabel(bool filterDotAndTailingZeros = false)
{
	applyFiltersAndUpdateLabel(filterDotAndTailingZeros);
}

void clearResultInputLabel()
{
	resultOrInputString = "";
	updateResultInputLabel();
}

void clearResultInputLabelIfTriggered(void)
{
	if(clearResultInputOnNextInput)
	{
		clearResultInputOnNextInput = false;
		clearResultInputLabel();
	}
}

void addDigitToInput(const char *digit)
{
	clearResultInputLabelIfTriggered();
	resultOrInputString.append(digit);
	updateResultInputLabel();
}

void toggleMinusInInput(void)
{
	if(resultOrInputString.find("-") == std::string::npos)
	{
		resultOrInputString.insert(0,"-");
		updateResultInputLabel();
		return;
	}

	resultOrInputString.erase(0,1);
	updateResultInputLabel();
}

void addDotToInput(void)
{
	if(resultOrInputString.find(".") == std::string::npos)
	{
		resultOrInputString.append(".");
		updateResultInputLabel();
	}
}

void removeLastDigitFromInput(void)
{
	if(resultOrInputString.empty())
	 { return; }
	resultOrInputString.erase(resultOrInputString.length()-1);
	updateResultInputLabel();
}

long double parseInput(void)
{
	return atof(resultOrInputString.c_str());
}








void clearCalculatorInputs(void)
{
	lastInput = 0.0;
	lastInputSaved = false;
	clearResultInputOnNextInput = false;
	currentOperation = NoOperation;
	clearResultInputLabel();
}


void InitCalculator(lv_event_t * e)
{
	clearCalculatorInputs();
}


void buttonCloseCalcApp(lv_event_t * e)
{
	// Tell the apphandler, that I want to stop my app
	Kernel::AppHandlerClass::getInstance()->stopApp();
}








void buttonOneClicked(lv_event_t * e)
{
	addDigitToInput("1");
}

void buttonTwoClicked(lv_event_t * e)
{
	addDigitToInput("2");	
}

void buttonThreeClicked(lv_event_t * e)
{
	addDigitToInput("3");
}

void buttonFourClicked(lv_event_t * e)
{
	addDigitToInput("4");
}

void buttonFiveClicked(lv_event_t * e)
{
	addDigitToInput("5");
}

void buttonSixClicked(lv_event_t * e)
{
	addDigitToInput("6");
}

void buttonSevenClicked(lv_event_t * e)
{
	addDigitToInput("7");
}

void buttonEightClicked(lv_event_t * e)
{
	addDigitToInput("8");
}

void buttonNineClicked(lv_event_t * e)
{
	addDigitToInput("9");
}

void buttonZeroClicked(lv_event_t * e)
{
	addDigitToInput("0");
}








void buttonMinusClicked(lv_event_t * e)
{
	toggleMinusInInput();
}

void buttonClearClicked(lv_event_t * e)
{
	clearCalculatorInputs();
}

void buttonDotClicked(lv_event_t * e)
{
	addDotToInput();
}

void buttonBackClicked(lv_event_t * e)
{
	removeLastDigitFromInput();
}

void buttonResultClicked(lv_event_t * e)
{
	long double currentInput = parseInput();
	long double result = (long double)0.0;

	switch(currentOperation)
	{
		case Addition:
			result = lastInput + currentInput;
			break;
		
		case Subsctraction:
			result = lastInput - currentInput;
			break;
		
		case Multiply:
			result = lastInput * currentInput;
			break;
		
		case Division:
			result = lastInput / currentInput;
			break;
		
		case SquareRoot:
		default:
			return;
	}

	updateResultInputLabel(result, true);
	currentOperation = NoOperation;
	clearResultInputOnNextInput = true;
}











void buttonMultiplyClicked(lv_event_t * e)
{
	if(lastInputSaved)
		{ buttonResultClicked(e); }

	lastInput = parseInput();
	lastInputSaved = true;

	currentOperation = Multiply;
	clearResultInputOnNextInput = true;
}

void buttonPlusClicked(lv_event_t * e)
{
	if(lastInputSaved)
		{ buttonResultClicked(e); }

	lastInput = parseInput();
	lastInputSaved = true;
	
	currentOperation = Addition;
	clearResultInputOnNextInput = true;
}

void buttonDivideClicked(lv_event_t * e)
{
	if(lastInputSaved)
		{ buttonResultClicked(e); }

	lastInput = parseInput();
	lastInputSaved = true;
	
	currentOperation = Division;
	clearResultInputOnNextInput = true;
}

void buttonSubstractClicked(lv_event_t * e)
{
	if(lastInputSaved)
		{ buttonResultClicked(e); }

	lastInput = parseInput();
	lastInputSaved = true;
	
	currentOperation = Subsctraction;
	clearResultInputOnNextInput = true;
}

void butttonRootClicked(lv_event_t * e)
{
	lastInput = parseInput();

	if(lastInput > 1.0)
	{
		lastInput = sqrt(lastInput);
		updateResultInputLabel(lastInput, true);
	}

	currentOperation = SquareRoot;
	clearResultInputOnNextInput = true;
}
