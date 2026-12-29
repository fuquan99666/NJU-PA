#include <am.h>
#include <nemu.h>

#define AUDIO_FREQ_ADDR      (AUDIO_ADDR + 0x00)
#define AUDIO_CHANNELS_ADDR  (AUDIO_ADDR + 0x04)
#define AUDIO_SAMPLES_ADDR   (AUDIO_ADDR + 0x08)
#define AUDIO_SBUF_SIZE_ADDR (AUDIO_ADDR + 0x0c)
#define AUDIO_INIT_ADDR      (AUDIO_ADDR + 0x10)
#define AUDIO_COUNT_ADDR     (AUDIO_ADDR + 0x14)

void __am_audio_init() {


}

void __am_audio_config(AM_AUDIO_CONFIG_T *cfg) {
  // read the audio configuration from the nemu backend
  cfg->present = true;
  cfg->bufsize = inl(AUDIO_SBUF_SIZE_ADDR); // read the sbuf_size 
}

void __am_audio_ctrl(AM_AUDIO_CTRL_T *ctrl) {
  // write the audio control info to the nemu backend 
  outl(AUDIO_FREQ_ADDR, ctrl->freq); // write freq
  outl(AUDIO_CHANNELS_ADDR, ctrl->channels); // write channels
  outl(AUDIO_SAMPLES_ADDR, ctrl->samples); // write samples

  // When to outl init addr is a good question, I think init when send the control info is a good choice !
  outl(AUDIO_INIT_ADDR, 1); // write init
}

void __am_audio_status(AM_AUDIO_STATUS_T *stat) {
  //read the audio status from the nemu backend 
  stat->count = inl(AUDIO_COUNT_ADDR); // read the used buffer size 
}

int write_pos = 0;

void __am_audio_play(AM_AUDIO_PLAY_T *ctl) {

  // write the audio play info to the nemu backend 

  // if the buffer space is not enough, wait
  int len = ctl->buf.end - ctl->buf.start;
  while (1) {
    int count = inl(AUDIO_COUNT_ADDR); // read the used buffer size
    if (count + len <= inl(AUDIO_SBUF_SIZE_ADDR)) {
      break;
    }
  }

  // the buffer space is enough
  uint8_t *buf = ctl->buf.start;
  int size = inl(AUDIO_SBUF_SIZE_ADDR);
  for (int i = 0; i < len; i += 1) {
    outb(AUDIO_SBUF_ADDR + (write_pos + i) % size, buf[i]);
  }

  write_pos = (write_pos + len) % size;

  // after writing the buffer, we need to update the count
  int count = inl(AUDIO_COUNT_ADDR);
  outl(AUDIO_COUNT_ADDR, count + len);
}
