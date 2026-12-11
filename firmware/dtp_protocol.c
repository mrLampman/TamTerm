#include <string.h>
#include "dtp_protocol.h"

uint16_t dtp_crc16(const uint8_t * data, uint16_t length) {
  uint16_t crc = 0xFFFF; //bits shifted left past 16 get discarded away
  for (uint16_t i = 0; i < length; i++) {
    crc ^= (uint16_t)data[i] << 8; //^= is XOR, shifts it by 8 bits to the left
    for (int bit = 0; bit < 8; bit++) {
      if (crc & 0x8000) { //check if leftmost bit is 1 
        crc <<= 1;
        crc ^= 0x1021;
      }
      else {
        crc <<= 1;
      }
    }
  }
  return crc;
}

uint16_t dtp_crc16_update(uint16_t crc, uint8_t byte) { //diff version for decoding
  crc ^= byte << 8;
  for (int i = 0; i < 8; i++) {
    if (crc & 0x8000) {
      crc <<= 1;
      crc ^= 0x1021;
    }
    else {
      crc <<= 1;
    }
  }
  return crc;
}

uint16_t dtp_encode(const DTPPacket *packet, uint8_t *output, uint16_t output_capacity) {
  if (packet->length > DTP_MAX_PAYLOAD) return 0; //error checking
  uint16_t required = packet->length + 8;
  if (required > DTP_MAX_PAYLOAD || output_capacity < required) return 0;
  uint16_t pos = 0;
  output[pos++] = DTP_MAGIC_1;
  output[pos++] = DTP_MAGIC_2;
  output[pos++] = packet->version;
  output[pos++] = packet->type;
  output[pos++] = packet->length & 0xFF;
  output[pos++] = packet->length >> 8;
  memcpy(&output[pos], packet->payload, packet->length);
  pos += packet->length;
  uint16_t crc = dtp_crc16(&output[2], pos-2);
  output[pos++]= crc & 0xFF;
  output[pos++] = crc >> 8;
  return pos;
}

void dtp_parser_reset(DTPParser * parser) {
  parser->state = DTP_WAIT_MAGIC_1;
  parser->payload_position = 0;
  parser->received_crc = 0;
  parser->running_crc = 0xFFFF;
  parser->last_byte_time = 0;
}

void dtp_parser_enable_timeout(DTPParser *parser, uint8_t enabled) {
  parser->timeout_enabled = enabled ? 1 : 0;
}

void dtp_parser_check_timeout(DTPParser *parser, uint32_t current_time, uint32_t timeout_ms) {
    if (!parser->timeout_enabled) return;
    if (parser->state == DTP_WAIT_MAGIC_1) return;
    if ((uint32_t)(current_time - parser->last_byte_time) >= timeout_ms) dtp_parser_reset(parser);
}

static uint8_t dtp_valid_type(uint8_t type) {return type >= DTP_HOST_DATA && type <= DTP_RESET;}

uint8_t dtp_feed(DTPParser * parser, uint8_t incoming, DTPPacket *completed_packet) { //is a state machine due to the entire packet not coming in at once 
  switch(parser->state) {
    case DTP_WAIT_MAGIC_1:
      if (incoming == DTP_MAGIC_1) parser->state = DTP_WAIT_MAGIC_2;
      break;

    case DTP_WAIT_MAGIC_2:
      if (incoming == DTP_MAGIC_1) parser->state = DTP_WAIT_MAGIC_2;
      else if (incoming == DTP_MAGIC_2) parser->state = DTP_READ_VERSION;
      else parser->state = DTP_WAIT_MAGIC_1;
      break;

    case DTP_READ_VERSION:
      if (incoming != DTP_VERSION) {
        dtp_parser_reset(parser);
        return 0;
      }
      parser->packet.version = incoming;
      parser->running_crc = dtp_crc16_update(parser->running_crc, incoming);
      parser->state = DTP_READ_TYPE;
      break;
    case DTP_READ_TYPE:
      if (!dtp_valid_type(incoming)) {
        dtp_parser_reset(parser);
        return 0;
      }
      parser->packet.type = incoming;
      parser->running_crc = dtp_crc16_update(parser->running_crc, incoming);
      parser->state = DTP_READ_LEN_LOW;
      break;
    case DTP_READ_LEN_LOW:
      parser->packet.length = incoming;
      parser->state = DTP_READ_LEN_HIGH;
      parser->running_crc = dtp_crc16_update(parser->running_crc, incoming);
      break;
    case DTP_READ_LEN_HIGH:
      parser->packet.length |= (uint16_t)incoming << 8;
      parser->running_crc = dtp_crc16_update(parser->running_crc, incoming);
      if (parser->packet.length > DTP_MAX_PAYLOAD) {
        dtp_parser_reset(parser);
        break;
      }
      parser->payload_position = 0;
      if (parser->packet.length == 0) parser->state = DTP_READ_CRC_LOW; 
      else parser->state = DTP_READ_PAYLOAD;
      break;
    case DTP_READ_PAYLOAD:
    if (parser->payload_position >= DTP_MAX_PAYLOAD) {
      dtp_parser_reset(parser);
      break;
    }
    parser->packet.payload[parser->payload_position] = incoming;
    parser->running_crc = dtp_crc16_update(parser->running_crc, incoming);
    parser->payload_position++;
    if (parser->payload_position == parser->packet.length) parser->state = DTP_READ_CRC_LOW;
    break;    
    case DTP_READ_CRC_LOW:
      parser->received_crc = incoming;
      parser->state = DTP_READ_CRC_HIGH;
      break;
    case DTP_READ_CRC_HIGH:
      parser->received_crc |= (uint16_t) incoming << 8;
      if (parser->received_crc == parser->running_crc) {
        *completed_packet = parser->packet;
        dtp_parser_reset(parser);
        return 1;
      }
      dtp_parser_reset(parser);
      return 0;
    default:
      dtp_parser_reset(parser);
      break;
  }
  return 0;
}
