# JARMIN 4.07 — بک‌اند صوت، میکروفون و حفظ BT/دوربین

این سند بک‌اند تولیدی مسیر PCM/میکروفون، مسیر صدای OEM و حفظ/بازگردانی وضعیت
بلوتوث فابریک و دوربین عقب را مشخص می‌کند. هیچ آدرس ثبات، کدک یا قابلیت سخت‌افزاری
حدس زده نشده است؛ آدرس‌ها/ماسک‌ها و hookهای انتقال نمونه توسط provider برد تأمین
می‌شوند.

## ۱. فایل‌ها و قرارداد

- `latest/usb/audio_backend407.h` و `latest/usb/audio_backend407.c`: بک‌اند تولیدی
  برای `jr_media407_ops` و `jr_oem407_ops` شامل:
  - **PCM خروجی**: `pcm_start`/`pcm_write`/`pcm_stop` سطح برد برای شروع/نوشتن/توقف
    واقعی نمونه‌ها؛ مدیریت byte order (media407 نمونهٔ سیم‌مرتب را می‌سازد)،
    اعتبارسنجی فرمت، mute/کنترل بهره با ثبات ۳۲ بیتی و ماسک/shift/حداکثر duty،
    حفظ بیت‌های دیگر ثبات و شمارش خطا/زمان نوشتن؛
  - **بدون پاپ**: پیش از `pcm_start` خروجی در ثبات mute و route روی CarPlay قرار
    می‌گیرد؛ `pcm_stop` پیش از توقف دستگاه در صورت نیاز mute را اعمال می‌کند؛
    `reset_output` قبل از reset دستگاه خروجی را بی‌صدا می‌کند تا مسیر stall بدون
    پاپ بازیابی شود؛
  - **میکروفون**: `mic_start`/`mic_read`/`mic_stop` سطح برد با اعتبارسنجی تعداد
    فریم/بافر و شمارنده خطا؛ فیلتر DC/هوم، gate، AGC و محدودساز در `media407`
    انجام می‌شود و بک‌اند می‌تواند config میکروفون/provider را از طریق callback
    `mic_config` تأمین کند؛
  - **مسیر صدای OEM**: `audio_route_oem` خروجی را در صورت باز بودن PCM بی‌صدا
    می‌کند، رجیستر route را به مقدار OEM می‌نویسد و read-back را بررسی می‌کند؛
  - **حفظ/بازگردانی Bluetooth فابریک**: `bluetooth_get/set` با سه فیلد رجیستری
    enabled/connected/profile، read-modify-write و read-back و حفظ بیت‌های دیگر؛
  - **دوربین عقب**: `rear_camera_get/set` با فیلد رجیستری active/inactive و
    read-back؛
  - `display_restore` پل به callback بازگردانی نمایشگر OEM برای `oem407`؛
  - آمار `jr_audio_backend407_stats` شامل شمارش open/close/write، خطاهای PCM/
    خروجی/route/میکروفون/BT/دوربین، reset، زمان نوشتن PCM و تعداد routeها.
- `latest/usb/assembly407.h` و `latest/usb/assembly407.c`: افزودن `media_override` و
  `oem_override` تا provider بتواند opsهای بک‌اند را مستقیم به مونتاژ بدهد؛ مسیر
  callbackهای خام قبلی دست‌خورده نیست.
- `latest/test/audio_backend407.c`: تست میزبان با رجیستر/کدک/میکروفون/BT/دوربین
  ساختگی روی همان قرارداد واقعی.

## ۲. الزامات config

- `read32/write32`، `pcm_start/pcm_write/pcm_stop`، `mic_start/mic_read/mic_stop`،
  `pcm_scratch` و `initial_gain` معتبر اجباری‌اند.
- فیلد بهره و mute خروجی نباید هم‌پوشانی داشته باشند؛ حداکثر duty باید در عرض
  فیلد جا شود.
- `route_mask` و مقادیر CarPlay/OEM باید معتبر و متفاوت باشند.
- فیلدهای Bluetooth (enabled/connected/profile) و دوربین عقب با ماسک/shift معتبر
  و مقادیر active/inactive متفاوت الزامی‌اند؛ در صورت اشتراک یک ثبات، ماسک‌ها نباید
  هم‌پوشانی داشته باشند.
- `mic_config` در صورت فعال بودن باید با اعتبارسنجی `media407` سازگار باشد؛
  watchdog صدای stall و retry مسیر OEM هم همان قواعد `media407`/`oem407` را دارند.
- `display_restore` اختیاری است اما برای بازگردانی کامل نمایشگر OEM باید توسط
  provider به بک‌اند نمایشگر/پلتفرم وصل شود.

## ۳. تأییدشده در میزبان/شبیه‌سازی

`test/audio_backend407.c` موارد زیر را پوشش می‌دهد:

- اعتبارسنجی config (hookها، بافر، gain/mute، route، BT/rear، mic_config، stall و
  retry)؛
- باز کردن PCM: mute قبل از شروع دستگاه، انتخاب route CarPlay، ترتیب byte-order و
  نرخ/کانال، failure در start، fade/unmute چهارمرحله‌ای `media407` روی ثبات خروجی
  با حفظ بیت‌های دیگر؛
- نوشتن PCM با ترتیب بایت big-endian و timestamp/RTP عبوری، خطای نوشتن و
  شمارنده/زمان نوشتن؛
- بازیابی stall صدا با mute قبل از reset و unmute بعدی؛
- توقف PCM با mute بودن دستگاه پیش از `pcm_stop`؛
- میکروفون: open/read/close، ترتیب بایت، timestamp، خطای خواندن/فریم اضافه،
  اعمال config فیلتر/AGC از طریق بک‌اند و فعال شدن high-pass؛
- OEM: گرفتن وضعیت اولیه BT/دوربین، حفظ BT هنگام تغییر بیرونی در CarPlay/fallback،
  بازگردانی دوربین/BT/route/نمایشگر در `return_oem`، mute قبل از سوییچ مسیر، شکست
  route و retry زمان‌بندی‌شده بدون از دست رفتن بازگردانی دوربین/BT/نمایشگر؛
- shutdown امن با mute/توقف PCM و میکروفون و رد callbackها پس از آن.

`test-host.sh` این تست را همراه تست‌های `media407` و `oem407` اجرا می‌کند و
build.sh ماژول را freestanding کامپایل می‌کند.

## ۴. آنچه فقط با RHB واقعی/اندازه‌گیری فیزیکی قابل اثبات است

1. آدرس/ماسک واقعی ثبات‌های کدک/DAC، route صدا، Bluetooth و دوربین عقب و
   read-back آن‌ها؛ هیچ آدرسی در کد ثابت نشده است.
2. قابلیت/فرمت واقعی PCM (endian، نرخ/کانال)، کیفیت خروجی، gain/mute خطی و نبود
   پاپ در قطع/بازگشت با بلندگو/تقویت‌کنندهٔ RHB.
3. ورودی واقعی میکروفون، سطح/نویز، اثر فیلتر high-pass/AGC/gate/limiter و
   هم‌زمانی با خروجی صدا.
4. مسیر صدای OEM (سوئیچ/تقویت‌کنندهٔ رادیو فابریک) و بازگشت کامل بدون پاپ و بدون
   قطع صدای OEM در خطا/قطعی/خاموشی.
5. خواندن/نوشتن واقعی وضعیت بلوتوث فابریک و دوربین عقب و حفظ/بازگردانی آن‌ها در
   طول CarPlay/fallback و بازگشت OEM؛ NAV/CD/DVD جزو این بک‌اند نیستند.
6. مصرف CPU/حافظه و تأخیر مسیر صدا/میکروفون روی هدف SH/ARM.
