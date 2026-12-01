/*
 * Minimal host replacement of the STM32 HAL: tick, GPIO and SPI types and
 * functions. Calls are forwarded to putm_test::HalMock (putm_test/hal_mock.hpp),
 * so a project's generated main.h and hardware wrappers compile unchanged.
 */
#ifndef PUTM_STM32_HAL_MOCK_H
#define PUTM_STM32_HAL_MOCK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef UNUSED
#define UNUSED(X) (void)(X)
#endif

#define HAL_MAX_DELAY 0xFFFFFFFFU

typedef enum {
  HAL_OK = 0x00U,
  HAL_ERROR = 0x01U,
  HAL_BUSY = 0x02U,
  HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

/* --- Tick --- */
uint32_t HAL_GetTick(void);
void HAL_Delay(uint32_t Delay);

/* --- GPIO --- */
typedef struct {
  uint32_t unused;
} GPIO_TypeDef;

typedef enum { GPIO_PIN_RESET = 0U, GPIO_PIN_SET } GPIO_PinState;

#define GPIO_PIN_0 ((uint16_t)0x0001)
#define GPIO_PIN_1 ((uint16_t)0x0002)
#define GPIO_PIN_2 ((uint16_t)0x0004)
#define GPIO_PIN_3 ((uint16_t)0x0008)
#define GPIO_PIN_4 ((uint16_t)0x0010)
#define GPIO_PIN_5 ((uint16_t)0x0020)
#define GPIO_PIN_6 ((uint16_t)0x0040)
#define GPIO_PIN_7 ((uint16_t)0x0080)
#define GPIO_PIN_8 ((uint16_t)0x0100)
#define GPIO_PIN_9 ((uint16_t)0x0200)
#define GPIO_PIN_10 ((uint16_t)0x0400)
#define GPIO_PIN_11 ((uint16_t)0x0800)
#define GPIO_PIN_12 ((uint16_t)0x1000)
#define GPIO_PIN_13 ((uint16_t)0x2000)
#define GPIO_PIN_14 ((uint16_t)0x4000)
#define GPIO_PIN_15 ((uint16_t)0x8000)
#define GPIO_PIN_All ((uint16_t)0xFFFF)

/* Distinct objects so ports can be compared in EXPECT_CALL matchers */
extern GPIO_TypeDef putm_hal_mock_gpio[6];
#define GPIOA (&putm_hal_mock_gpio[0])
#define GPIOB (&putm_hal_mock_gpio[1])
#define GPIOC (&putm_hal_mock_gpio[2])
#define GPIOD (&putm_hal_mock_gpio[3])
#define GPIOE (&putm_hal_mock_gpio[4])
#define GPIOF (&putm_hal_mock_gpio[5])

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
void HAL_GPIO_WritePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState);
void HAL_GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);

/* --- SPI --- */
/* Handles (hspi1, ...) are defined in generated spi.c, which is not compiled
 * on host: define them in the test, e.g. SPI_HandleTypeDef hspi1{}; */
typedef struct {
  void *Instance;
} SPI_HandleTypeDef;

HAL_StatusTypeDef HAL_SPI_Transmit(SPI_HandleTypeDef *hspi, const uint8_t *pData,
                                   uint16_t Size, uint32_t Timeout);
HAL_StatusTypeDef HAL_SPI_Receive(SPI_HandleTypeDef *hspi, uint8_t *pData, uint16_t Size,
                                  uint32_t Timeout);
HAL_StatusTypeDef HAL_SPI_TransmitReceive(SPI_HandleTypeDef *hspi, const uint8_t *pTxData,
                                          uint8_t *pRxData, uint16_t Size,
                                          uint32_t Timeout);

#ifdef __cplusplus
}
#endif

#endif /* PUTM_STM32_HAL_MOCK_H */
