/*
 * adc.c
 *
 *  Created on: 8 Aug 2026
 *      Author: vez767
 */


#include "adc.h"

#include "stm32f4xx.h"

volatile uint16_t adc_data[2];

/*
 * Requirement: Initialize ADC1 and multiplexer sequence to continuously sample Channel 0 (Potentiometer) and Channel 1 (LDR) for analog telemetry.
 * Constraint: Explicitly configure PA0 and PA1 to Analog Mode to isolate the digital Schmitt trigger, preventing signal distortion and excess power draw.
 */

void ADC_Init(void){

	RCC->APB2ENR |= (1U << 8); //ADC1
	RCC->AHB1ENR |= (1U << 0); //GPIOA

	GPIOA->MODER |= (0XFU << 0); // Analogue mode[11] - Pins 0 & 1

	ADC1->CR2 |= (1U << 0); // ADCONV ON
	ADC1->SQR1 |= (1U << 20); // 2 conversions

	ADC1->SQR3 &= ~(0x3FFU << 0); // SQ1 & 2
	ADC1->SQR3 |= (1U << 5);

	ADC1->CR1 |= (1U << 8); // Enable SCAN mode
	ADC1->CR2 |= (1U << 1); // Enable Continuous conversion mode

	ADC1->SMPR2 &= ~(0x3FU << 0);       // Clear SMP0 and SMP1
	ADC1->SMPR2 |= (0x24U << 0);		// 0b100 100 - 84 cycles

}

/*
 * Requirement: Establish a direct hardware pipeline (DMA2) to autonomously transfer analogue data (Potentiometer and LDR) into system memory.
 * Constraint: DMA must be  configured in Circular Mode with Memory Increment enabled to safely and continuously update the 2-element volatile array.
 */
void ADC_DMA_Init(void){

	RCC->AHB1ENR |= (1U << 22);//DMA2EN

	ADC1->CR2 |= (1U << 8) | (1U << 9);

	DMA2_Stream0->CR &= ~( (7U << 25) | (3U << 11) | (3U << 13));
	DMA2_Stream0->CR |= (1U << 8) | (1U << 10) | (1U << 11) | (1U << 13);

	DMA2_Stream0->PAR = (uint32_t) &(ADC1->DR);
	DMA2_Stream0->M0AR = (uint32_t) &adc_data[0];
	DMA2_Stream0->NDTR = 2;

	DMA2_Stream0->CR |= (1U << 0);

	ADC1->CR2 |=  (1U << 30);

}
