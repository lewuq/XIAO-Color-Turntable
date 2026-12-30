#pragma once
#include <esp_ota_ops.h>
// File = 4-byte RW1+role, little-endian length, HMAC-SHA256(header[0:8]+app), app.
struct Transfer{
 esp_ota_handle_t handle=0;const esp_partition_t *target=nullptr;
 mbedtls_md_context_t ctx{};
 uint8_t hdr[40]{};uint32_t used=0,len=0,received=0;
 void cancel(){
  if(handle)esp_ota_abort(handle);
  mbedtls_md_free(&ctx);*this=Transfer{};
 }
 bool feed(const uint8_t *data,size_t size){
  if(used<40){
   size_t k=min(size,size_t(40-used));memcpy(hdr+used,data,k);
   used+=k;size-=k;data+=k;
   if(used<40)return true;
   memcpy(&len,hdr+4,4);
   target=esp_ota_get_next_update_partition(nullptr);
   if(memcmp(hdr,"RW1",3)||hdr[3]!=role||!target||len<1024||len>target->size)return false;
   if(mbedtls_md_setup(&ctx,mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),1)||
      mbedtls_md_hmac_starts(&ctx,(const unsigned char*)OTA_KEY,strlen(OTA_KEY))||
      mbedtls_md_hmac_update(&ctx,hdr,8))return false;
   if(esp_ota_begin(target,OTA_WITH_SEQUENTIAL_WRITES,&handle)!=ESP_OK)return false;
  }
  if(!size)return true;
  if(size>len-received||mbedtls_md_hmac_update(&ctx,data,size)||esp_ota_write(handle,data,size)!=ESP_OK)return false;
  received+=size;return true;
 }
 bool finish(){
  uint8_t tag[32];
  if(!handle||received!=len||mbedtls_md_hmac_finish(&ctx,tag)||!equalTag(tag,hdr+8))return false;
  auto result=esp_ota_end(handle);handle=0;
  return result==ESP_OK&&esp_ota_set_boot_partition(target)==ESP_OK;
 }
} transfer;
