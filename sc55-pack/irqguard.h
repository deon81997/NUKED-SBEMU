#ifndef _IRQGUARD_H_
#define _IRQGUARD_H_
#include "sbemu/platform.h"

//guard the virtual irq to prevent it pass to default IVT handler (bios)
//I've never seen any problem without the guard for my laptop, but it will get more compatibility

#ifdef __cplusplus
extern "C" {
#endif

//install/reinstall
BOOL IRQGUARD_Install(uint8_t irq);

//uninstall
BOOL IRQGUARD_Uninstall();

//SBEMU /U: vector + our handler + the previous one (far pointers); 0 = not installed
int IRQGUARD_Info(uint8_t* vec, uint32_t* ours, uint32_t* old);
//SBEMU /U: vector already given back, free the memory
void IRQGUARD_Forget(void);
//enable irq guard
void IRQGUARD_Enable();

//disable irq guard
void IRQGUARD_Disable();

#ifdef __cplusplus
}
#endif

#endif