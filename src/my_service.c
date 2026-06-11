#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/logging/log.h>
#include "my_ble_service.h"

LOG_MODULE_REGISTER(my_ble_svc, LOG_LEVEL_INF);

static bool notify_enabled = false;

// スマホ側でNotifyのON/OFFが切り替えられた時のコールバック (cccd_callback相当)
static void my_ccc_cfg_changed(const struct bt_gatt_attr *attr, uint16_t value) {
    notify_enabled = (value == BT_GATT_CCC_NOTIFY);
    if (notify_enabled) {
        LOG_INF("'Notify' enabled");
    } else {
        LOG_INF("'Notify' disabled");
    }
}

// スマホからWrite（コマンド）を受信した時のコールバック (write_callback相当)
static ssize_t on_write(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                        const void *buf, uint16_t len, uint16_t offset, uint8_t flags) {
    if (len == 0) {
        LOG_ERR("Command length error");
        return 0;
    }

    const uint8_t *data = buf;
    uint8_t command = data[0];
    
    LOG_INF("Received command: %d", command);

    switch (command) {
        case 0: LOG_INF("Command 0: start/stop measurement"); break;
        case 1: LOG_INF("Command 1: LED current +"); break;
        case 2: LOG_INF("Command 2: LED current -"); break;
        case 3: LOG_INF("Command 3: Offset +"); break;
        case 4: LOG_INF("Command 4: Offset -"); break;
        default: LOG_WRN("Unknown command received"); break;
    }

    return len;
}

// サービスの定義 (setupTestService相当)
BT_GATT_SERVICE_DEFINE(my_sensor_svc,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_MY_SERVICE),
    
    // Notifyキャラクタリスティックの定義
    BT_GATT_CHARACTERISTIC(BT_UUID_MY_NOTIFY_CHRC,
                           BT_GATT_CHRC_NOTIFY,
                           BT_GATT_PERM_NONE, // NotifyはRead/Write権限不要
                           NULL, NULL, NULL),
    BT_GATT_CCC(my_ccc_cfg_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
    
    // Writeキャラクタリスティックの定義
    BT_GATT_CHARACTERISTIC(BT_UUID_MY_WRITE_CHRC,
                           BT_GATT_CHRC_WRITE,
                           BT_GATT_PERM_WRITE, // 書き込み権限
                           NULL, on_write, NULL),
);

// ダミーデータを送信する関数 (notifyTask相当)
int my_service_send_notify(uint8_t *data, uint16_t len) {
    if (!notify_enabled) {
        return -EACCES; // Notifyが有効でなければ送らない
    }
    // 最初のキャラクタリスティック属性を取得して送信
    return bt_gatt_notify(NULL, &my_sensor_svc.attrs[1], data, len);
}