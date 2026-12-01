#include "putm_test/hal_mock.hpp"

#include <gtest/gtest.h>

GPIO_TypeDef putm_hal_mock_gpio[6]{};

namespace {

putm_test::HalMock *active_mock = nullptr;

putm_test::HalMock *mock(const char *function) {
  if (active_mock == nullptr) {
    ADD_FAILURE() << function << "() called without putm_test::HalMock";
  }
  return active_mock;
}

} // namespace

namespace putm_test {

HalMock::HalMock() {
  EXPECT_EQ(active_mock, nullptr) << "only one putm_test::HalMock may exist at a time";
  active_mock = this;
}

HalMock::~HalMock() { active_mock = nullptr; }

} // namespace putm_test

extern "C" {

uint32_t HAL_GetTick(void) {
  auto *m = mock(__func__);
  return m ? m->HAL_GetTick() : 0;
}

void HAL_Delay(uint32_t Delay) {
  if (auto *m = mock(__func__)) {
    m->HAL_Delay(Delay);
  }
}

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin) {
  auto *m = mock(__func__);
  return m ? m->HAL_GPIO_ReadPin(GPIOx, GPIO_Pin) : GPIO_PIN_RESET;
}

void HAL_GPIO_WritePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState) {
  if (auto *m = mock(__func__)) {
    m->HAL_GPIO_WritePin(GPIOx, GPIO_Pin, PinState);
  }
}

void HAL_GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin) {
  if (auto *m = mock(__func__)) {
    m->HAL_GPIO_TogglePin(GPIOx, GPIO_Pin);
  }
}

HAL_StatusTypeDef HAL_SPI_Transmit(SPI_HandleTypeDef *hspi, const uint8_t *pData,
                                   uint16_t Size, uint32_t Timeout) {
  auto *m = mock(__func__);
  return m ? m->HAL_SPI_Transmit(hspi, pData, Size, Timeout) : HAL_ERROR;
}

HAL_StatusTypeDef HAL_SPI_Receive(SPI_HandleTypeDef *hspi, uint8_t *pData, uint16_t Size,
                                  uint32_t Timeout) {
  auto *m = mock(__func__);
  return m ? m->HAL_SPI_Receive(hspi, pData, Size, Timeout) : HAL_ERROR;
}

HAL_StatusTypeDef HAL_SPI_TransmitReceive(SPI_HandleTypeDef *hspi, const uint8_t *pTxData,
                                          uint8_t *pRxData, uint16_t Size,
                                          uint32_t Timeout) {
  auto *m = mock(__func__);
  return m ? m->HAL_SPI_TransmitReceive(hspi, pTxData, pRxData, Size, Timeout) : HAL_ERROR;
}

void Error_Handler(void) {
  if (auto *m = mock(__func__)) {
    m->Error_Handler();
  }
}

} // extern "C"
