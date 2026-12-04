void keyboard_setup(void);
void keyboard_init(void);
void keyboard_task(void);

void qmk_pico_core_init(void) {
  keyboard_setup();
  keyboard_init();
}

void qmk_pico_core_task(void) {
  keyboard_task();
}
