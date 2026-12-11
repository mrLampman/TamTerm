#ifndef DTP_PROTOCOL_H
#define DTP_PROTOCOL_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
  #endif
  #define DTP_MAGIC_1       0xD7
  #define DTP_MAGIC_2       0x54
  #define DTP_VERSION       0x01
  #define DTP_MAX_PAYLOAD   1024
  #define DTP_PACKET_OVERHEAD 8
  #define DTP_MAX_PACKET_SIZE (DTP_MAX_PAYLOAD + DTP_PACKET_OVERHEAD)

  // Message types
  #define DTP_HOST_DATA       0x01
  #define DTP_KEY_EVENT       0x02
  #define DTP_TERMINAL_REPLY  0x03
  #define DTP_HELLO           0x04
  #define DTP_HELLO_ACK       0x05
  #define DTP_PING            0x06
  #define DTP_PONG            0x07
  #define DTP_RESET           0x08

  // Parser states
  #define DTP_WAIT_MAGIC_1    0
  #define DTP_WAIT_MAGIC_2    1
  #define DTP_READ_VERSION    2
  #define DTP_READ_TYPE       3
  #define DTP_READ_LEN_LOW    4
  #define DTP_READ_LEN_HIGH   5
  #define DTP_READ_PAYLOAD    6
  #define DTP_READ_CRC_LOW    7
  #define DTP_READ_CRC_HIGH   8

  // key events
  #define DTP_KEY_PRESSED  0x01
  #define DTP_KEY_RELEASED 0x00
  #define DTP_MOD_LCTRL  0x01
  #define DTP_MOD_LSHIFT 0x02
  #define DTP_MOD_LALT   0x04
  #define DTP_MOD_LGUI   0x08
  #define DTP_MOD_RCTRL  0x10
  #define DTP_MOD_RSHIFT 0x20
  #define DTP_MOD_RALT   0x40
  #define DTP_MOD_RGUI   0x80

  typedef struct {
    uint8_t version;
    uint8_t type;
    uint16_t length;
    uint8_t payload[DTP_MAX_PAYLOAD];
  } DTPPacket;

  typedef struct {
    uint8_t state;
    DTPPacket packet;
    uint16_t payload_position;
    uint16_t received_crc;
    uint16_t running_crc;
    // Used to track incomplete packets.
    uint32_t last_byte_time;
    uint8_t timeout_enabled;
  } DTPParser;

  uint16_t dtp_crc16(const uint8_t *data, uint16_t length);
  uint16_t dtp_crc16_update(uint16_t crc, uint8_t byte);
  uint16_t dtp_encode(const DTPPacket *packet, uint8_t *output, uint16_t output_capacity);
  void dtp_parser_reset(DTPParser *parser);
  uint8_t dtp_feed(DTPParser *parser, uint8_t incoming, DTPPacket *completed_packet);
  void dtp_parser_enable_timeout(DTPParser *parser, uint8_t enabled);
  void dtp_parser_check_timeout(DTPParser *parser, uint32_t current_time, uint32_t timeout_ms);
#ifdef __cplusplus
}
#endif
#endif

