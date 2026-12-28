/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <common.h>
#include <device/map.h>
#include <SDL2/SDL.h>

enum {
  reg_freq,
  reg_channels,
  reg_samples,
  reg_sbuf_size,
  reg_init,
  reg_count,
  nr_reg
};

static uint8_t *sbuf = NULL;
static uint32_t *audio_base = NULL;
static uint32_t read_pos = 0;

static void audio_callback(void *userdata, Uint8 *stream, int len) {
  // this callback is called when the audio device needs more data to play
  // we need to read the data from the sbuf and fill it into the stream
  uint32_t count = audio_base[reg_count];
  uint32_t n = (count < len)? count : len;
  uint32_t size = audio_base[reg_sbuf_size];
  for (int i = 0; i < n; i++) {
    stream[i] = sbuf[(read_pos + i) % size];
  }

  if (count < len) {
    memset(stream + n, 0, len - count);
  }

  audio_base[reg_count] -= n;
  read_pos = (read_pos + n) % size;

}

static void audio_init() {
  SDL_AudioSpec s = {};
  s.format = AUDIO_S16SYS;  // 假设系统中音频数据的格式总是使用16位有符号数来表示
  s.userdata = NULL;        // 不使用
  s.freq = audio_base[reg_freq];
  s.channels = audio_base[reg_channels];
  s.samples = audio_base[reg_samples];
  s.callback = audio_callback;

  SDL_InitSubSystem(SDL_INIT_AUDIO);
  SDL_OpenAudio(&s, NULL);
  SDL_PauseAudio(0);
}

static void audio_io_handler(uint32_t offset, int len, bool is_write) {
  // this handler is called when freq, channels, samples, sbuf_size, init or count is read or written
  switch (offset)
  {
  case sizeof(uint32_t) * reg_init:
    if (is_write) {
      // the am code send init , freq, channels, samples to create a new audio 
      audio_init();
    }
    break;
  case sizeof(uint32_t) * reg_sbuf_size:
    assert(!is_write);
    audio_base[reg_sbuf_size] = CONFIG_SB_SIZE;
    break;
  
  default:
    // it seems for other registers, we do not need to do anything...
    break;
  }
}

void init_audio() {
  uint32_t space_size = sizeof(uint32_t) * nr_reg;
  audio_base = (uint32_t *)new_space(space_size);
  audio_base[reg_count] = 0;
#ifdef CONFIG_HAS_PORT_IO
  add_pio_map ("audio", CONFIG_AUDIO_CTL_PORT, audio_base, space_size, audio_io_handler);
#else
  add_mmio_map("audio", CONFIG_AUDIO_CTL_MMIO, audio_base, space_size, audio_io_handler);
#endif

  sbuf = (uint8_t *)new_space(CONFIG_SB_SIZE);
  add_mmio_map("audio-sbuf", CONFIG_SB_ADDR, sbuf, CONFIG_SB_SIZE, NULL);
}
