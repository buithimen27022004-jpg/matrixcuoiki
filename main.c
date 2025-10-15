/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "spi.h"
#include "gpio.h"
#include <string.h>
#include <stdbool.h>

/* -------------------- Khai báo ph?n c?ng -------------------- */
#define MAX7219_CS_PORT GPIOA
#define MAX7219_CS_PIN  GPIO_PIN_2
#define BUTTON_PORT GPIOB
#define BUTTON_PIN  GPIO_PIN_0

/* -------------------- Bi?n toàn c?c -------------------- */
extern SPI_HandleTypeDef hspi1;
volatile bool paused = true;    // M?c d?nh d?ng (chua ch?y)
volatile bool started = false;  // Chua b?t d?u

/* -------------------- Nguyên m?u -------------------- */
void SystemClock_Config(void);
void Error_Handler(void);

/* -------------------- MAX7219 Giao ti?p -------------------- */
static void MAX7219_Send(uint8_t addr, uint8_t data)
{
    uint8_t tx[2] = { addr, data };
    HAL_GPIO_WritePin(MAX7219_CS_PORT, MAX7219_CS_PIN, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, tx, 2, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(MAX7219_CS_PORT, MAX7219_CS_PIN, GPIO_PIN_SET);
}

static void MAX7219_Init(void)
{
    MAX7219_Send(0x09, 0x00); // Decode mode: none
    MAX7219_Send(0x0A, 0x08); // Intensity
    MAX7219_Send(0x0B, 0x07); // Scan limit (8 digits)
    MAX7219_Send(0x0C, 0x01); // Normal operation
    MAX7219_Send(0x0F, 0x00); // Display test off
}

static void MAX7219_Clear(void)
{
    for (uint8_t i = 1; i <= 8; i++)
        MAX7219_Send(i, 0x00);
}

/* -------------------- Font 8x8 ký t? -------------------- */
const uint8_t Font8x8[][8] = {
    {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00}, // A
    {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00}, // B
    {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00}, // C
    {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00}, // D
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00}, // E
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00}, // F
    {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3C,0x00}, // G
    {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00}, // H
    {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, // I
    {0x1E,0x0C,0x0C,0x0C,0x6C,0x6C,0x38,0x00}, // J
    {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00}, // K
    {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00}, // L
    {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00}, // M
    {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00}, // N
    {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // O
    {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00}, // P
    {0x3C,0x66,0x66,0x66,0x6E,0x6C,0x36,0x00}, // Q
    {0x7C,0x66,0x66,0x7C,0x78,0x6C,0x66,0x00}, // R
    {0x3C,0x66,0x30,0x18,0x0C,0x66,0x3C,0x00}, // S
    {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00}, // T
    {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // U
    {0x66,0x66,0x66,0x66,0x3C,0x3C,0x18,0x00}, // V
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00}, // W
    {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00}, // X
    {0x66,0x66,0x3C,0x18,0x18,0x18,0x18,0x00}, // Y
    {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00}, // Z
    {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00}, // 0
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, // 1
    {0x3C,0x66,0x06,0x0C,0x30,0x60,0x7E,0x00}, // 2
    {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00}, // 3
    {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00}, // 4
    {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00}, // 5
    {0x3C,0x66,0x60,0x7C,0x66,0x66,0x3C,0x00}, // 6
    {0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x00}, // 7
    {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00}, // 8
    {0x3C,0x66,0x66,0x3E,0x06,0x06,0x3C,0x00}  // 9
};

/* -------------------- Hi?n th? 1 ký t? -------------------- */
static void MAX7219_DisplayChar(const uint8_t *ch)
{
    for (uint8_t row = 0; row < 8; row++)
        MAX7219_Send(row + 1, ch[row]);
}

/* -------------------- MAIN -------------------- */
int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_SPI1_Init();

    HAL_GPIO_WritePin(MAX7219_CS_PORT, MAX7219_CS_PIN, GPIO_PIN_SET);
    MAX7219_Init();
    MAX7219_Clear();

    uint8_t index = 0;
    uint8_t total = sizeof(Font8x8) / 8;
    uint8_t lastButtonState = GPIO_PIN_SET;
    uint8_t currentState;

    while (1)
    {
        // Ð?c nút và ch?ng d?i
        currentState = HAL_GPIO_ReadPin(BUTTON_PORT, BUTTON_PIN);
        if (currentState != lastButtonState)
        {
            HAL_Delay(30); // debounce
            currentState = HAL_GPIO_ReadPin(BUTTON_PORT, BUTTON_PIN);
            if (currentState == GPIO_PIN_RESET && lastButtonState == GPIO_PIN_SET)
            {
                if (!started)
                {
                    started = true;
                    paused = false;
                }
                else
                {
                    paused = !paused; // Ðang ch?y thì d?ng, dang d?ng thì ch?y
                }
            }
            lastButtonState = currentState;
        }

        if (started && !paused)
        {
            MAX7219_DisplayChar(Font8x8[index]);
            index = (index + 1) % total;
            HAL_Delay(800);
        }
        else
        {
            HAL_Delay(50);
        }
    }
}

/* -------------------- SystemClock_Config -------------------- */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    Error_Handler();

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
    Error_Handler();
}

/* -------------------- Error_Handler -------------------- */
void Error_Handler(void)
{
  __disable_irq();
  while (1) {}
}
