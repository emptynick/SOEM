#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <stdint.h>

#include "soem/soem.h"

// IO databuffer
static char IOmap[4096];
// Expected working counter
static int expectedInputWKC;
static int expectedOutputWKC;
// List of network adapters
static ec_adaptert * adapters = NULL;

static ecx_contextt ctx;

// Connect to network interface
// nic: The interface ID
// return: true=success / false=failure
boolean __stdcall soem_open(char* nic) {
	return ecx_init(&ctx, nic) > 0;
}

// Close the connection
void __stdcall soem_close(void) {
	ecx_close(&ctx);
}

#define ALL_DEVICES_OP_STATE	0	// All devices are in OP state
#define NO_DEVICES_FOUND		1	// No devices found
#define NOT_ALL_OP_STATE		2	// Not all devices are in OP state

// Configure attached devices
// return status: 0=All devices are in OP state / 1=No devices found / 2=Not all devices are in OP state
int __stdcall soem_config(void) {	
	// Find devices and compare them
	if (ecx_config_init(&ctx) > 0) {
      ecx_config_map_group(&ctx, &IOmap, 0);
		ecx_configdc(&ctx);
		
		printf("Devices mapped, state to SAFE_OP.\n");

      ec_groupt *group = &ctx.grouplist[0];
		
		// Request SAFE_OP state for all devices
		ecx_statecheck(&ctx, 0, EC_STATE_SAFE_OP,	EC_TIMEOUTSTATE * 4);
		
		expectedOutputWKC = (group->outputsWKC * 2);
		expectedInputWKC = group->inputsWKC;
		
		// Request OP state
		ctx.slavelist[0].state = EC_STATE_OPERATIONAL;
		// send one valid process data to make outputs in device happy
		ecx_send_processdata(&ctx);
		ecx_receive_processdata(&ctx, EC_TIMEOUTRET);
		ecx_writestate(&ctx, 0);
		int chk = 40;
		// Wait for devices to become operational
		do {
			ecx_send_processdata(&ctx);
			ecx_receive_processdata(&ctx, EC_TIMEOUTRET);
         ecx_statecheck(&ctx, 0, EC_STATE_OPERATIONAL, 50000);
		} while (chk-- && (ctx.slavelist[0].state != EC_STATE_OPERATIONAL));
		
		if (ctx.slavelist[0].state == EC_STATE_OPERATIONAL) {
			return ALL_DEVICES_OP_STATE;
		}

		return NOT_ALL_OP_STATE;
	}

	return NO_DEVICES_FOUND;
}

// Get amount of devices
// return: The number of devices
int __stdcall soem_getDeviceCount(void) {
	return ctx.slavecount;
}


int __stdcall soem_getExpectedInputWorkingCount(void) {
	return expectedInputWKC;
}

int __stdcall soem_getExpectedOutputWorkingCount(void) {
	return expectedOutputWKC;
}

// Get current state of all devices
// return: The state of all devices
int __stdcall soem_getCurrentState(void) {
	return ecx_readstate(&ctx);
}

// Get state of a specific device
// device: The index of the device
// return: The status of the device
int __stdcall soem_getState(int device) {
	return ctx.slavelist[device].state;
}

// Get AL status of a specific device
// device: The index of the device
// return: The AL status of the device
int __stdcall soem_getALStatusCode(int device)
{
	return ctx.slavelist[device].ALstatuscode;
}

// Get AL status description for a specific device
// device: The index of the device
// desc: Buffer of 31 chars to store the description
void __stdcall soem_getALStatusDesc(int device, char* desc) {
	snprintf(desc, 31, "%s", ec_ALstatuscode2string( ctx.slavelist[device].ALstatuscode));
}

// Request a state for a specific device
// device: The index of the device
// state: The state requested
void __stdcall soem_requestState(int device, int state) {
	ctx.slavelist[device].state = state;
	ecx_writestate(&ctx, device);
}

// Get the name for a device
// device: The index of the device
// name: Buffer of 31 chars to store the name
void __stdcall soem_getName(int device, char* name) {
	snprintf(name, 31, "%s", ctx.slavelist[device].name );
}

// Transfer PDO
// return: 
int __stdcall soem_transferPDO(void) {
   ecx_send_processdata(&ctx);
	return ecx_receive_processdata(&ctx, EC_TIMEOUTRET);
}

// Get input PDO of device
// device: The index of the device
// offset: Offset address
// return: Bytes read
uint8_t __stdcall soem_getInputPDO(int device, int offset) {
	uint8_t ret = 0;
	
	if (device <= ctx.slavecount) {
		ret = ctx.slavelist[device].inputs[offset];
	}

	return ret;
}

// Set output PDO
// device: The index of the device
// offset: Offset address
// value: Byte to be written
void __stdcall soem_setOutputPDO(int device, int offset, uint8_t value) {
	if (device <= ctx.slavecount) {
		ctx.slavelist[device].outputs[offset] = value;
	}
}

// Get output bits for a device
// device: The index of the device
// return: The amount of output bits
int __stdcall soem_getOutputBits(int device) {
	return ctx.slavelist[device].Obits;
}

// Get input bits for a device
// device: The index of the device
// return: The amount of input bits
int __stdcall soem_getInputBits(int device) {
	return ctx.slavelist[device].Ibits;
}

// Get amount of network adapters
// return: Number of adapters
int __stdcall soem_findAdapters(void) {
	adapters = ec_find_adapters();
	
	int num = 0;
	ec_adaptert * adapter = adapters;
	while (adapter != NULL) {
		adapter = adapter->next;
		num++;
	}

	return num;
}

// Get name of a network adapter
// index: The index of the adapter
// name: Buffer to store the name in
void __stdcall soem_getAdapterName(int index, char* name) {
	int num = 0;
	ec_adaptert * adapter = adapters;
	while (adapter != NULL) {
		if (num == index) {
			strcpy(name, adapter->name);
			return;
		}
		adapter = adapter->next;
		num++;
	}
	name[0] = '\0';
}

// Get description of a network adapter
// index: The index of the adapter
// desc: Buffer to store the description in
void __stdcall soem_getAdapterDesc(int index, char* desc) {
	int num = 0;
	ec_adaptert * adapter = adapters;
	while (adapter != NULL) {
		if (num == index) {
			strcpy(desc, adapter->desc);
			return;
		}
		adapter = adapter->next;
		num++;
	}
	desc[0] = '\0';
}