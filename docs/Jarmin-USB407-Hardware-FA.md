# JARMIN 4.07 — لایهٔ سخت‌افزاری USB جلو و داشبورد (R8A66597)

این سند پیاده‌سازی و مرز شواهد لایهٔ USB را برای دو پورت فیزیکی رادیو مشخص می‌کند.
هیچ آدرس پایهٔ رجیستر، شمارهٔ پین یا قابلیت داده برای پورت جلو حدس زده نشده است.

## ۱. فایل‌ها و قرارداد

- `latest/usb/r8_usb407.h` و `latest/usb/r8_usb407.c`: لایهٔ تولیدی R8A66597 برای
  دسترسی ۱۶ بیتی ترتیب‌دار به رجیسترها، بررسی مسیر `PORT0`، نصب EP0/descriptor،
  pull-up، drain، بازگشت به حالت host، سرویس اتصال/قطع و stream bulk PIO.
- `latest/usb/r8_board.h` و `latest/usb/r8_board.c`: افزودن `port0_route_slot` و
  `slot_mask` برای پشتیبانی از هر دو slot (۰ = داشبورد، ۱ = جلو/faceplate) با حفظ
  رفتار پیش‌فرض faceplate-only برای فراخوان‌های قدیمی.
- `latest/usb/r8_role.c`: پذیرش slot های ۰ و ۱ در `jr_r8_begin_local`؛ سیاست انتخاب
  مسیر فرانت در `dual_role` و `front_bind` دست‌نخورده مانده است.
- `latest/test/r8_usb407.c`: تست میزبان با مدل رجیستر/رجیستر FIFO؛
- `latest/build_radio.sh`: کامپایل و لینک این ماژول در `radio-407-LAB.o` (SH-2A).
- `latest/test-host.sh`: ساخت و اجرای تست میزبان.

نقشهٔ رجیسترها بر اساس R8A66597 است: `SYSCFG0=0x00`، `CFIFO=0x14`،
`CFIFOSEL=0x20`، `CFIFOCTR=0x22`، `INTENB0=0x30`، `INTSTS0=0x40`، `USBREQ=0x54`،
`USBADDR=0x50`، `DCPCFG=0x5C`، `DCPMAXP=0x5E`، `DCPCTR=0x60`، `PIPESEL=0x64`،
`PIPECFG=0x68`، `PIPEBUF=0x6A`، `PIPEMAXP=0x6C` و `PIPE1CTR..PIPE9CTR=0x70..0x80`.
آدرس پایهٔ پنجرهٔ رجیستر از `jr_r8_usb407_config.regs` یا callbackهای ۱۶ بیتی/۸ بیتی
تأمین می‌شود و در کد ثابت نشده است.

## ۲. چه چیزی در کد کامل شده است

| بخش | رفتار پیاده‌شده |
|---|---|
| خواندن/نوشتن ۱۶ بیتی | دسترسی `volatile uint16_t` با barrier و بررسی alignment/محدوده؛ callbackهای اختیاری bus برای glue برد و تست؛ نوشتن بایت FIFO برای طول فرد مطابق قرارداد بیرونی R8 |
| بررسی `PORT0` | `port0_route_slot(slot, generation)`؛ قبل از acquire و در alive؛ reject برای slot/gen نامعتبر و تغییر نسل |
| EP0 / descriptor | نصب `DCPCFG/DCPMAXP/DCPCTR`، فعال‌سازی interruptهای دستگاه، خواندن setup از `USBREQ/USBVAL/USBINDX/USBLENG`، پاسخ `GET_DESCRIPTOR` با `jr_ep0_descriptor` و چند بسته‌ای/zlp، `SET_ADDRESS`، `SET_CONFIGURATION`، `SET_INTERFACE`، `GET_STATUS` و `CLEAR/SET_FEATURE` |
| pull-up | تغییر و بازخوانی بیت `DPRPU` در `SYSCFG0` |
| drain | توقف و پاک‌سازی FIFOها، DCP و pipeهای ۱ تا ۹، بررسی `PBUSY` با مهلت، پاک‌سازی status |
| بازگشت به host | ذخیرهٔ وضعیت اولیهٔ host شامل `SYSCFG`, `PINCFG`, `DMA0CFG`, `INTENB`, `BRDY/NRDY/BEMPENB`, `SOFCFG`, `DVSTCTR0`, DCP و تنظیمات pipeها؛ بازنشانی به host بدون pull-up و بررسی `SCKE|DCFM` |
| جابه‌جایی نقش | از طریق `r8_role` (`JR_ROLE_BEGIN/POLL/RESTORE`) و host control اختیاری؛ تست با درخواست‌های 0x53/0x51 و quiesce |
| اتصال/قطع | سرویس `VBINT`/`DVST`، تشخیص `VBSTS`/`DVSQ`، پاک‌سازی پیکربندی و bulk در قطع یا reset |
| stream bulk | پیکربندی pipeهای ۳ (IN) و ۴ (OUT) از descriptor configuration، خواندن/نوشتن PIO با timeout، پشتیبانی طول فرد، بستهٔ صفر و رد داده بعد از قطع |

قرارداد `jr_device_stream` در این لایه مثل مسیر رادیویی `radio_io_dispatch` است:
`receive`/`send` در موفقیت `0` و در خطا `-1` برمی‌گردانند.

## ۳. رفتار پورت داشبورد و پورت جلو

- **داشبورد (slot 0):** شاهد فعلی، استفادهٔ فریمور استوک برای iPod audio است؛ یعنی
  مسیر دادهٔ USB در حالت host روی این پورت وجود دارد. لایهٔ Jarmin برای این slot
  تست شده و می‌تواند role swap و stream device را اجرا کند، اما خود role swap روی
  آیفون واقعی هنوز اندازه‌گیری فیزیکی نشده است.
- **جلو/faceplate (slot 1):** شاهد فعلی فقط شارژ بودن پورت جلو است. تا زمانی که
  اتصال D+/D− این پورت به R8A66597 و پاسخ enumeration روی RHB اندازه‌گیری نشود،
  **ادعای پشتیبانی داده برای پورت جلو نمی‌شود**؛ لایهٔ سخت‌افزاری برای این slot نیز
  پیاده و تست شده است تا در صورت تأیید سیم‌کشی قابل استفاده باشد.
- سیاست انتخاب مسیر برای bring-up اکنون داشبورد (slot 0) را ترجیح می‌دهد و
  faceplate (slot 1) به‌عنوان fallback حفظ شده است: `dual_role` و
  `jarmin_usb_ports_changed` ابتدا slot 0 را امتحان می‌کنند و
  `early_usb` با فیلد `dashboard` یا `jr_bind_front_slot` هر دو سوکت را
  پشتیبانی می‌کند (مقدار پیش‌فرض صفر همان رفتار قبلی faceplate است).
  مسیر واقعی `PORT0` هر سوکت همچنان باید روی برد اندازه‌گیری شود.

## ۴. تأییدشده در تست/شبیه‌سازی

- تست میزبان `test/r8_usb407.c`: اعتبارسنجی init و alignment؛ خواندن/نوشتن ۱۶ بیتی؛
  مسیر `PORT0` برای هر دو slot و نسل؛ arm/pull-up؛ EP0 با descriptorهای ۱۸/۳۲/۷۲
  بایتی و پاسخ چندبسته‌ای؛ `SET_ADDRESS` و `SET_CONFIGURATION`؛ پیکربندی pipeهای
  ۳/۴؛ stream bulk با طول فرد، بستهٔ صفر، timeout، جابه‌جایی ۱۰۲۴ بایت و قطع؛
  drain با خطای `PBUSY` و بازیابی؛ بازگشت کامل رجیسترهای host؛ role swap برای هر دو
  slot با درخواست‌های 0x53/0x51.
- build/link ARM (`build.sh`) و build/link SH (`build_radio.sh`) در CI/زنجیره اجرا
  می‌شوند؛ این تأیید فقط کامپایل و لینک است، نه اجرا روی سخت‌افزار.

## ۵. آنچه فقط روی RHB قابل اثبات است

1. آدرس و پنجرهٔ فیزیکی رجیستر R8A66597، ترتیب بایت/لاین FIFO و endianness واقعی
   bus در SH-2A؛ در کد هیچ آدرسی ثابت نشده است.
2. مسیر واقعی `PORT0`، GPIO/سوئیچ انتخاب پورت جلو/داشبورد و نسل اتصال؛
3. وضعیت واقعی `VBUS`/`VBSTS`، IRQ، reset و pull-up (ولتاژ D+/D− و دیده‌شدن device
   روی host)؛
4. descriptorهای واقعی VID/PID/endpoint و پاسخ‌های EP0 آیفون برای enumeration و
   configuration؛
5. درخواست‌های host-control 0x53/0x51 و quiesce پیش از role swap روی آیفون واقعی؛
6. صحت بازگشت کامل رجیسترهای host پس از پایان/خطا و کارکرد دوبارهٔ حالت OEM
   (شامل iPod audio روی پورت داشبورد)؛
7. پشتیبانی دادهٔ پورت جلو؛ فقط پس از اندازه‌گیری D+/D− و enumeration می‌توان
   «پشتیبانی داده» را برای آن اعلام کرد.
