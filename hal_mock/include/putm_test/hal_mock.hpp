#pragma once

// gmock for the STM32 HAL functions declared in stm32_hal_mock.h.
// Create one HalMock in the test (fixture member); while it exists all HAL calls
// go to it. A HAL call without a HalMock fails the test.

#include "stm32_hal_mock.h"

#include <gmock/gmock.h>

namespace putm_test {

class HalMock {
public:
  HalMock();
  ~HalMock();
  HalMock(const HalMock &) = delete;
  HalMock &operator=(const HalMock &) = delete;

  MOCK_METHOD(uint32_t, HAL_GetTick, ());
  MOCK_METHOD(void, HAL_Delay, (uint32_t delay));

  MOCK_METHOD(GPIO_PinState, HAL_GPIO_ReadPin, (GPIO_TypeDef * port, uint16_t pin));
  MOCK_METHOD(void, HAL_GPIO_WritePin,
              (GPIO_TypeDef * port, uint16_t pin, GPIO_PinState state));
  MOCK_METHOD(void, HAL_GPIO_TogglePin, (GPIO_TypeDef * port, uint16_t pin));

  MOCK_METHOD(HAL_StatusTypeDef, HAL_SPI_Transmit,
              (SPI_HandleTypeDef * hspi, const uint8_t *tx, uint16_t size, uint32_t timeout));
  MOCK_METHOD(HAL_StatusTypeDef, HAL_SPI_Receive,
              (SPI_HandleTypeDef * hspi, uint8_t *rx, uint16_t size, uint32_t timeout));
  MOCK_METHOD(HAL_StatusTypeDef, HAL_SPI_TransmitReceive,
              (SPI_HandleTypeDef * hspi, const uint8_t *tx, uint8_t *rx, uint16_t size,
               uint32_t timeout));

  // Error_Handler() from generated main.h (hangs on target)
  MOCK_METHOD(void, Error_Handler, ());
};

} // namespace putm_test
