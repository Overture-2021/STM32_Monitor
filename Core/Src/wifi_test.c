#include "main.h"
#include "../../Drivers/BSP/Components/es_wifi/es_wifi.h"

#include <stdio.h>
#include <string.h>

static UART_HandleTypeDef huart_log;
static SPI_HandleTypeDef hspi_wifi;
static ES_WIFIObject_t wifi_obj;
static uint8_t wifi_tx_staging[ES_WIFI_DATA_SIZE + ES_WIFI_PAYLOAD_SIZE + 32U];
static uint16_t wifi_tx_staged_len = 0U;

#define WIFI_SSID              "HONOR 80 GT"
#define WIFI_PASS              "24682468"
#define WIFI_SERVER_IP_0       192
#define WIFI_SERVER_IP_1       168
#define WIFI_SERVER_IP_2       180
#define WIFI_SERVER_IP_3       53
#define WIFI_SERVER_PORT       5000

static void wifi_fail(void)
{
    while (1) {
        HAL_Delay(200);
    }
}

static void wifi_log(const char *msg)
{
    HAL_UART_Transmit(&huart_log, (uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
}

static void wifi_log_status(const char *step, ES_WIFI_Status_t status)
{
    char buf[96];
    (void)snprintf(buf, sizeof(buf), "%s: %d\r\n", step, (int)status);
    wifi_log(buf);
}

static void UART1_Log_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_USART1_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOB, &gpio);

    huart_log.Instance = USART1;
    huart_log.Init.BaudRate = 115200;
    huart_log.Init.WordLength = UART_WORDLENGTH_8B;
    huart_log.Init.StopBits = UART_STOPBITS_1;
    huart_log.Init.Parity = UART_PARITY_NONE;
    huart_log.Init.Mode = UART_MODE_TX_RX;
    huart_log.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart_log.Init.OverSampling = UART_OVERSAMPLING_16;
    huart_log.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    huart_log.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

    if (HAL_UART_Init(&huart_log) != HAL_OK) {
        wifi_fail();
    }
}

static void ISM43362_GPIO_Init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;

    gpio.Pin = ISM43362_RST_Pin;
    HAL_GPIO_Init(ISM43362_RST_GPIO_Port, &gpio);

    gpio.Pin = ISM43362_BOOT0_Pin;
    HAL_GPIO_Init(ISM43362_BOOT0_GPIO_Port, &gpio);

    gpio.Pin = ISM43362_WAKEUP_Pin;
    HAL_GPIO_Init(ISM43362_WAKEUP_GPIO_Port, &gpio);

    gpio.Pin = ISM43362_SPI3_CSN_Pin;
    HAL_GPIO_Init(ISM43362_SPI3_CSN_GPIO_Port, &gpio);

    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_NOPULL;
    gpio.Pin = ISM43362_DRDY_EXTI1_Pin;
    HAL_GPIO_Init(ISM43362_DRDY_EXTI1_GPIO_Port, &gpio);

    HAL_GPIO_WritePin(ISM43362_SPI3_CSN_GPIO_Port, ISM43362_SPI3_CSN_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(ISM43362_BOOT0_GPIO_Port, ISM43362_BOOT0_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ISM43362_WAKEUP_GPIO_Port, ISM43362_WAKEUP_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ISM43362_RST_GPIO_Port, ISM43362_RST_Pin, GPIO_PIN_SET);
}

static void SPI3_WiFi_Init(void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_SPI3_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = INTERNAL_SPI3_SCK_Pin | INTERNAL_SPI3_MISO_Pin | INTERNAL_SPI3_MOSI_Pin;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF6_SPI3;
    HAL_GPIO_Init(GPIOC, &gpio);

    hspi_wifi.Instance = SPI3;
    hspi_wifi.Init.Mode = SPI_MODE_MASTER;
    hspi_wifi.Init.Direction = SPI_DIRECTION_2LINES;
    hspi_wifi.Init.DataSize = SPI_DATASIZE_16BIT;
    hspi_wifi.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi_wifi.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi_wifi.Init.NSS = SPI_NSS_SOFT;
    hspi_wifi.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
    hspi_wifi.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi_wifi.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi_wifi.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi_wifi.Init.CRCPolynomial = 7;
    hspi_wifi.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
    hspi_wifi.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;

    if (HAL_SPI_Init(&hspi_wifi) != HAL_OK) {
        wifi_fail();
    }
}

static void ISM43362_ResetPulse(void)
{
    HAL_GPIO_WritePin(ISM43362_RST_GPIO_Port, ISM43362_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(ISM43362_RST_GPIO_Port, ISM43362_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(1200);
}

static void WiFi_ShortDelayUs(uint32_t us)
{
    uint32_t cycles = (SystemCoreClock / 1000000U) * us / 6U;
    while (cycles-- > 0U) {
        __NOP();
    }
}

static void WiFi_SPI_CSN_Low(void)
{
    HAL_GPIO_WritePin(ISM43362_SPI3_CSN_GPIO_Port, ISM43362_SPI3_CSN_Pin, GPIO_PIN_RESET);
    WiFi_ShortDelayUs(15);
}

static void WiFi_SPI_CSN_High(void)
{
    HAL_GPIO_WritePin(ISM43362_SPI3_CSN_GPIO_Port, ISM43362_SPI3_CSN_Pin, GPIO_PIN_SET);
    WiFi_ShortDelayUs(15);
}

static int WiFi_SPI_WaitDrdyHigh(uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();
    while (HAL_GPIO_ReadPin(ISM43362_DRDY_EXTI1_GPIO_Port, ISM43362_DRDY_EXTI1_Pin) == GPIO_PIN_RESET) {
        if ((HAL_GetTick() - start) >= timeout_ms) {
            return -1;
        }
    }
    return 0;
}

static int8_t WIFI_IO_Init(uint16_t mode)
{
    static uint8_t hw_ready = 0;

    if (!hw_ready) {
        ISM43362_GPIO_Init();
        SPI3_WiFi_Init();
        hw_ready = 1;
    }

    ISM43362_ResetPulse();
    wifi_tx_staged_len = 0U;
    if (WiFi_SPI_WaitDrdyHigh(3000) != 0) {
        return -1;
    }
    {
        uint16_t tx_dummy = 0x00AA;
        uint16_t rx_dummy = 0;
        uint32_t start = HAL_GetTick();

        WiFi_SPI_CSN_Low();
        while (HAL_GPIO_ReadPin(ISM43362_DRDY_EXTI1_GPIO_Port, ISM43362_DRDY_EXTI1_Pin) == GPIO_PIN_SET) {
            if (HAL_SPI_TransmitReceive(&hspi_wifi, (uint8_t *)&tx_dummy, (uint8_t *)&rx_dummy, 1, 100) != HAL_OK) {
                WiFi_SPI_CSN_High();
                return -1;
            }
            if ((HAL_GetTick() - start) > 1000U) {
                break;
            }
        }
        WiFi_SPI_CSN_High();
    }

    if (mode == ES_WIFI_RESET) {
        return 1;
    }
    return 0;
}

static int8_t WIFI_IO_DeInit(void)
{
    wifi_tx_staged_len = 0U;
    (void)HAL_SPI_DeInit(&hspi_wifi);
    return 0;
}

static void WIFI_IO_Delay(uint32_t ms)
{
    HAL_Delay(ms);
}

static int8_t WIFI_IO_FlushTx(uint32_t timeout)
{
    uint16_t tx_word;
    uint16_t rx_dummy;
    uint16_t i;

    if (wifi_tx_staged_len == 0U) {
        return 0;
    }
    if (WiFi_SPI_WaitDrdyHigh(timeout) != 0) {
        wifi_tx_staged_len = 0U;
        return -1;
    }

    WiFi_SPI_CSN_Low();
    for (i = 0; i < wifi_tx_staged_len; i += 2U) {
        uint8_t first = wifi_tx_staging[i];
        uint8_t second = ((i + 1U) < wifi_tx_staged_len) ? wifi_tx_staging[i + 1U] : (uint8_t)'\n';
        tx_word = (uint16_t)first | ((uint16_t)second << 8);
        if (HAL_SPI_TransmitReceive(&hspi_wifi, (uint8_t *)&tx_word, (uint8_t *)&rx_dummy, 1, timeout) != HAL_OK) {
            WiFi_SPI_CSN_High();
            wifi_tx_staged_len = 0U;
            return -1;
        }
    }
    WiFi_SPI_CSN_High();
    wifi_tx_staged_len = 0U;

    return 0;
}

static int16_t WIFI_IO_Send(uint8_t *data, uint16_t len, uint32_t timeout)
{
    (void)timeout;

    if ((data == NULL) || (len == 0U)) {
        return 0;
    }

    if (((uint32_t)wifi_tx_staged_len + (uint32_t)len) > sizeof(wifi_tx_staging)) {
        if (WIFI_IO_FlushTx(3000U) != 0) {
            return -1;
        }
        if (len > sizeof(wifi_tx_staging)) {
            return -1;
        }
    }

    memcpy(&wifi_tx_staging[wifi_tx_staged_len], data, len);
    wifi_tx_staged_len += len;
    return (int16_t)len;
}

static int16_t WIFI_IO_Receive(uint8_t *data, uint16_t len, uint32_t timeout)
{
    uint16_t tx_dummy = 0x00AA;
    uint16_t rx_word = 0;
    uint16_t max_len = (len > 0U) ? len : (ES_WIFI_DATA_SIZE - 1U);
    uint16_t rx = 0;
    uint32_t start = HAL_GetTick();
    uint8_t first_removed = 1;

    if ((data == NULL) || (max_len == 0U)) {
        return -1;
    }
    if (WIFI_IO_FlushTx(timeout) != 0) {
        return -1;
    }
    if (WiFi_SPI_WaitDrdyHigh(timeout) != 0) {
        return -1;
    }

    WiFi_SPI_CSN_Low();
    while ((HAL_GPIO_ReadPin(ISM43362_DRDY_EXTI1_GPIO_Port, ISM43362_DRDY_EXTI1_Pin) == GPIO_PIN_SET) &&
           (rx < max_len)) {
        if (HAL_SPI_TransmitReceive(&hspi_wifi, (uint8_t *)&tx_dummy, (uint8_t *)&rx_word, 1, timeout) != HAL_OK) {
            break;
        }

        if (first_removed && (rx_word == 0x0A0DU)) {
            first_removed = 0;
            continue;
        }
        first_removed = 0;

        data[rx++] = (uint8_t)(rx_word & 0x00FFU);
        if (rx < max_len) {
            data[rx++] = (uint8_t)((rx_word >> 8) & 0x00FFU);
        }

        if ((HAL_GetTick() - start) > timeout) {
            break;
        }
    }
    WiFi_SPI_CSN_High();

    while ((rx > 0U) && (data[rx - 1U] == 0x15U)) {
        rx--;
    }

    return (int16_t)rx;
}

static uint8_t WiFi_HasValidIp(const ES_WIFIObject_t *obj)
{
    return (uint8_t)!((obj->NetSettings.IP_Addr[0] == 0U) &&
                      (obj->NetSettings.IP_Addr[1] == 0U) &&
                      (obj->NetSettings.IP_Addr[2] == 0U) &&
                      (obj->NetSettings.IP_Addr[3] == 0U));
}

ES_WIFI_Status_t TCPSendString(const char *text)
{
    ES_WIFI_Status_t ret;
    ES_WIFI_Conn_t conn;
    uint16_t sent_len = 0;
    uint16_t payload_len;
    uint8_t *payload;

    if ((text == NULL) || (text[0] == '\0')) {
        return ES_WIFI_STATUS_ERROR;
    }

    payload = (uint8_t *)text;
    payload_len = (uint16_t)strlen(text);
    if (payload_len > ES_WIFI_PAYLOAD_SIZE) {
        return ES_WIFI_STATUS_ERROR;
    }

    memset(&conn, 0, sizeof(conn));
    conn.Type = ES_WIFI_TCP_CONNECTION;
    conn.Number = 0;
    conn.RemotePort = WIFI_SERVER_PORT;
    conn.RemoteIP[0] = WIFI_SERVER_IP_0;
    conn.RemoteIP[1] = WIFI_SERVER_IP_1;
    conn.RemoteIP[2] = WIFI_SERVER_IP_2;
    conn.RemoteIP[3] = WIFI_SERVER_IP_3;

    ret = ES_WIFI_StartClientConnection(&wifi_obj, &conn);
    if (ret != ES_WIFI_STATUS_OK) {
        wifi_log_status("ES_WIFI_StartClientConnection failed", ret);
        return ret;
    }

    HAL_Delay(200);
    ret = ES_WIFI_SendData(&wifi_obj, conn.Number, payload, payload_len, &sent_len, 5000);
    if ((ret != ES_WIFI_STATUS_OK) || (sent_len != payload_len)) {
        wifi_log("First send failed, retrying once...\r\n");
        HAL_Delay(200);
        sent_len = 0;
        ret = ES_WIFI_SendData(&wifi_obj, conn.Number, payload, payload_len, &sent_len, 5000);
    }
    if ((ret != ES_WIFI_STATUS_OK) || (sent_len != payload_len)) {
        wifi_log_status("ES_WIFI_SendData failed", ret);
        (void)ES_WIFI_StopClientConnection(&wifi_obj, &conn);
        return (ret == ES_WIFI_STATUS_OK) ? ES_WIFI_STATUS_ERROR : ret;
    }

    (void)ES_WIFI_StopClientConnection(&wifi_obj, &conn);
    return ES_WIFI_STATUS_OK;
}

void wifi_test_run(void)
{
    ES_WIFI_Status_t ret;
    char buf[96];
    uint32_t start_ms;
    uint32_t last_log_ms;

    UART1_Log_Init();
    wifi_log("ISM43362 wifi test start (SPI3)\r\n");

    memset(&wifi_obj, 0, sizeof(wifi_obj));
    ret = ES_WIFI_RegisterBusIO(&wifi_obj,
                                WIFI_IO_Init,
                                WIFI_IO_DeInit,
                                WIFI_IO_Delay,
                                WIFI_IO_Send,
                                WIFI_IO_Receive);
    if (ret != ES_WIFI_STATUS_OK) {
        wifi_log_status("ES_WIFI_RegisterBusIO failed", ret);
        wifi_fail();
    }

    ret = ES_WIFI_Init(&wifi_obj);
    if (ret != ES_WIFI_STATUS_OK) {
        wifi_log_status("ES_WIFI_Init failed", ret);
        wifi_fail();
    }
    wifi_log("Wifi Init Pass\n");
    ret = ES_WIFI_Connect(&wifi_obj, WIFI_SSID, WIFI_PASS, ES_WIFI_SEC_WPA_WPA2);
    if (ret != ES_WIFI_STATUS_OK) {
        wifi_log_status("ES_WIFI_Connect failed", ret);
        wifi_fail();
    }
    wifi_log("Wifi Connect Pass\n");
    wifi_log("Polling ES_WIFI_GetNetworkSettings + DHCP IP...\r\n");
    start_ms = HAL_GetTick();
    last_log_ms = start_ms;
    while (1) {
        ret = ES_WIFI_GetNetworkSettings(&wifi_obj);

        if ((ret == ES_WIFI_STATUS_OK) && (WiFi_HasValidIp(&wifi_obj) != 0U)) {
            break;
        }

        if ((HAL_GetTick() - start_ms) > 45000U) {
            (void)snprintf(buf, sizeof(buf),
                           "WiFi wait timeout: getnet=%d ip=%u.%u.%u.%u\r\n",
                           (int)ret,
                           wifi_obj.NetSettings.IP_Addr[0],
                           wifi_obj.NetSettings.IP_Addr[1],
                           wifi_obj.NetSettings.IP_Addr[2],
                           wifi_obj.NetSettings.IP_Addr[3]);
            wifi_log(buf);
            wifi_fail();
        }

        if ((HAL_GetTick() - last_log_ms) >= 1000U) {
            (void)snprintf(buf, sizeof(buf),
                           "Waiting: getnet=%d ip=%u.%u.%u.%u\r\n",
                           (int)ret,
                           wifi_obj.NetSettings.IP_Addr[0],
                           wifi_obj.NetSettings.IP_Addr[1],
                           wifi_obj.NetSettings.IP_Addr[2],
                           wifi_obj.NetSettings.IP_Addr[3]);
            wifi_log(buf);
            last_log_ms = HAL_GetTick();
        }

        HAL_Delay(200);
    }
    wifi_log("AP association confirmed\r\n");

    ret = ES_WIFI_GetNetworkSettings(&wifi_obj);
    if (ret != ES_WIFI_STATUS_OK) {
        wifi_log_status("ES_WIFI_GetNetworkSettings failed", ret);
        wifi_fail();
    }
    (void)snprintf(buf, sizeof(buf), "IP: %u.%u.%u.%u\r\n",
                   wifi_obj.NetSettings.IP_Addr[0],
                   wifi_obj.NetSettings.IP_Addr[1],
                   wifi_obj.NetSettings.IP_Addr[2],
                   wifi_obj.NetSettings.IP_Addr[3]);
    wifi_log(buf);

    ret = TCPSendString("Hello!");
    if (ret != ES_WIFI_STATUS_OK) {
        wifi_fail();
    }
    wifi_log("Payload sent: Hello!\r\n");

    //(void)ES_WIFI_Disconnect(&wifi_obj);
    wifi_log("ISM43362 wifi test done\r\n");

    //while (1) {
    //    HAL_Delay(1000);
    //}
}
