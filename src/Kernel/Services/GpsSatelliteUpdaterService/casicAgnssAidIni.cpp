#include <string.h>
#include <stdio.h>
#include "casicAgnssAidIni.hpp"

/************************************************************
Name: isLeapYear
Function: Leap year judge
Input: year
Output: 1 = leap year, 0 = common year
************************************************************/
int isLeapYear(int year)
{	
	if ((year & 0x3) != 0)
	{						
		return 0;
	}	
	else if ((year % 400) == 0)
	{						
		return 1;
	}	
	else if ((year % 100) == 0)
	{						
		return 0;
	}	
	else
	{						
		return 1;
	}
}

/*************************************************************************
Name: 	gregorian2SvTime
Function: 	Convert time format. GPS time start from 1980.01.06. 
Input: 	pDateTime, struct pointer, standard time format
Output: pAidIni, struct pointer, WN and TOW.
*************************************************************************/
void gregorian2SvTime(DATETIME_STR *pDateTime, AID_INI_STR *pAidIni)
{	
	int DayMonthTable[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
	int i, dn, wn;
	double tod, tow;

	// time of day
	tod = pDateTime->hour * 3600 + pDateTime->minute * 60 + pDateTime->second + pDateTime->ms / 1000.0;
	
	// reference time: 1980.1.6
	dn = pDateTime->day;
	// year->day
	for (i = 1980; i < (pDateTime->year); i++)
	{
		if (isLeapYear(i))
		{
			dn += 366;
		}			
		else
		{
			dn += 365;
		}
	}
	dn -= 6;
	// month->day
	if (isLeapYear(pDateTime->year))
	{
		DayMonthTable[1] = 29;
	}		
	for (i = 1; i < pDateTime->month; i++)
	{
		dn += DayMonthTable[i-1];
	}		

	// week number and time of week
	wn	= (dn / 7);						
	tow = (dn % 7) * 86400 + tod + 17;	

	if (tow >= 604800)
	{
		wn++;
		tow -= 604800;
	}

	pAidIni->wn 	= wn;
	pAidIni->tow 	= tow;
}

/*************************************************************************
Name: casicAgnssAidIni
Function: Convert assited time and position to Binary format and output.
Input: dateTime, including time valid flag ( 1 = valid )
		  lla, including position valid flag ( 1 = valid )
Output: aidIniMsg[66], character array, assisted data packet, fixed length
*************************************************************************/
void casicAgnssAidIni(DATETIME_STR dateTime, POS_LLA_STR lla, char aidIniMsg[66])
{
	AID_INI_STR aidIni;
	int ckSum, i;
	int *pDataBuff = (int*)&aidIni;

	gregorian2SvTime(&dateTime, &aidIni);
	
	aidIni.df			= 0;
	aidIni.xOrLat		= lla.lat;
	aidIni.yOrLon		= lla.lon;
	aidIni.zOrAlt		= lla.alt;
	aidIni.fAcc			= 0;
	aidIni.posAcc		= 0;
	aidIni.tAcc			= 0;
	aidIni.timeSource	= 0;
	
	aidIni.flags 		= 0x20;											
	aidIni.flags 		= aidIni.flags | ((lla.valid 	  == 1) << 0); 	// BIT0: position valid flag
	aidIni.flags 		= aidIni.flags | ((dateTime.valid == 1) << 1); 	// BIT1: time valid flag

	// Assisted data packaging
	ckSum = 0x010B0038;
	for (i = 0; i < 14; i++)
	{
		ckSum += pDataBuff[i];
	}
	
	aidIniMsg[0] = 0xBA;
	aidIniMsg[1] = 0xCE;
	aidIniMsg[2] = 0x38;		// LENGTH
	aidIniMsg[3] = 0x00;
	aidIniMsg[4] = 0x0B;		// CLASS	ID
	aidIniMsg[5] = 0x01;		// MESSAGE	ID
	
	memcpy(&aidIniMsg[6],  (char*)(&aidIni), 56);
	memcpy(&aidIniMsg[62], (char*)(&ckSum),  4);
	
	return;
}
