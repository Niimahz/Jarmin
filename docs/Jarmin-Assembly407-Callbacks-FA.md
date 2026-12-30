# JARMIN 4.07 — طبقه‌بندی مرجع callbackهای `assembly407`

این سند فهرست مرجع `struct jr_assembly407_ops` و وابستگی‌های بوت در `usb/assembly407.h`
برای پیاده‌سازی provider سخت‌افزاری RHB است. هیچ callback ساختگی به‌جای سخت‌افزار واقعی
معرفی نشده و هر مورد جداگانه با چهار برچسب زیر مشخص شده است:

- **پ**: پیاده‌سازی/سیم‌کشی/اعتبارسنجی در کد تولیدی مخزن کامل است.
- **ن**: بخشی از رفتار یا اعتبارسنجی در کد تولیدی ناقص است.
- **ش**: فقط با callback ساختگی یا مدل‌شده در تست میزبان/شبیه‌ساز تأیید شده است.
- **ف**: اثبات نهایی نیازمند آزمون فیزیکی روی Uconnect 430N RHB یا آیفون واقعی است.

همهٔ callbackهای سخت‌افزاری در نهایت **ف** دارند؛ چون هنوز هیچ تست فیزیکی روی RHB انجام
نشده است. «تست میزبان» یعنی تست‌های `latest/test-host.sh` با fake/شبیه‌ساز، نه اجرای
واقعی روی دستگاه. اعداد: ۶۷ callback تابعی داخل `struct jr_assembly407_ops`، ۸ callback
در `boot` و ۷ callback در `struct jr_r8_board_hw` که از طریق `usb_board` لازم می‌شوند
(مجموع ۸۲ callback). فیلدهای غیرcallback نیز در بخش ۶ آمده‌اند.

## ۱. تلفن، USB و پایهٔ audio/state

| callback / فیلد | نقش در تولید | وضعیت | سرویس/دادهٔ واقعی 4.07 | تست میزبان | آزمون فیزیکی لازم |
|---|---|---|---|---|---|
| `open_phone` | `bridge_open_phone`؛ باز کردن stream فیزیکی تلفن، سپس bind نگهبان USB | **پ/ش/ف** | interface و endpointهای واقعی پورت جلو/داشبورد، نقش USB device، آدرس/config دستگاه، callbackهای bulk IN/OUT، drain/cancel هنگام قطع | `test/assembly407.c`: `test_full_session`, `test_audio_pop_suppression`, `test_usb_guard_recovery`, `test_usb_guard_clean_detach` | اتصال آیفون به پورت جلو و داشبورد، enumeration، transfer واقعی و قطع/وصل |
| `close_phone` | `bridge_close_phone`؛ توقف صوت، fallback OEM، بستن stream | **پ/ش/ف** | بستن امن endpoint/stream و آزادسازی/فنس‌کردن نسل قبلی بدون دادهٔ کهنه | `test/assembly407.c`: `test_full_session`, `test_audio_pop_suppression`, `test_usb_guard_clean_detach` | بستن/قطع در میانهٔ انتقال و بازگشت سالم به OEM |
| `preflight` | `bridge_preflight`؛ اگر NULL باشد ۱ (آماده) برمی‌گردد | **پ/ش/ف** | بررسی واقعی آمادگی پورت/USB/دستگاه؛ provider باید شرط‌های سخت‌افزاری واقعی را تعیین کند | `test/assembly407.c`: `test_full_session` (نتیجهٔ ۱ و ۰) | پیش‌نیاز واقعی اتصال و رفتار وقتی پورت/گره آماده نیست |
| `audio_config` | `bridge_audio_config`؛ config کانال audio پایهٔ bridge | **پ/ش/ف** | کدک/DAC یا مسیر audio پایهٔ 4.07؛ rate/channel/format واقعی؛ در `prepare_bridge` وجودش اجباری چک نمی‌شود | `test/assembly407.c`: `test_full_session` (forward و failure) | فرمت/نرخ/کانال واقعی و مسیر صدای پایه |
| `audio_frame` | `bridge_audio_frame`؛ تحویل بستهٔ audio پایه | **پ/ش/ف** | sink واقعی audio پایه/بافر DMA؛ اندازه و timestamp بسته | `test/assembly407.c`: `test_full_session` | پخش/اندازه‌گیری واقعی هم‌زمان با CarPlay |
| `audio_reset` | `bridge_audio_reset` و `platform_pcm_reset` (reset خروجی PCM) | **پ/ش/ف** | reset واقعی مسیر audio/DAC و توقف تمیز stream؛ در صورت NULL فقط no-op است | `test/assembly407.c`: `test_full_session`, `test_audio_stall_recovery`, `test_audio_pop_suppression` | reset واقعی مسیر صوت هنگام قطع/خطا/OEM |
| `state` | `bridge_state`؛ گزارش state به لایهٔ بالاتر | **پ/ش/ف** | callback وضعیت واقعی UI/OEM؛ در `bridge407` اختیاری و no-op در نبود آن | `test/assembly407.c`: `test_full_session` | مشاهدهٔ state واقعی در چرخهٔ اتصال/قطع روی RHB |

## ۲. نمایشگر، ویدئو، تاچ و بک‌لایت

| callback | نقش | وضعیت | سرویس/دادهٔ واقعی 4.07 | تست میزبان | آزمون فیزیکی |
|---|---|---|---|---|---|
| `display_allowed` | `session_display_allowed` → `display407`؛ گرفتن مالکیت نمایشگر و بررسی CarPlay/OEM | **پ/ش/ف** | API واقعی arbitration/ownership نمایشگر 4.07 و آزادکردن UI OEM | `test/assembly407.c`: `test_full_session`, `test_touch_calibration_screen`; `test/display407.c` | گرفتن/پس‌دادن مالکیت روی RHB بدون خرابی تصویر OEM |
| `display_restore` | بازگرداندن مالکیت/تصویر OEM پس از پایان جلسه | **پ/ش/ف** | مسیر real restore نمایشگر و UI OEM | `test/assembly407.c`: `test_full_session`, `test_audio_pop_suppression`, `test_button_integration`; `test/display407.c` | بازگشت واقعی به UI/دوربین/رادیو OEM |
| `decode` | `platform_decode`؛ decode یک دسترسی H.264 به RGB565 | **پ/ش/ف** | دیکودر واقعی H.264 (نمادهای `h264bsd*` در provider موجود است) یا API decode تأییدشده 4.07؛ فرمت خروجی RGB565 و طول عمر بافر؛ بک‌اند `display_backend407` مسیر YUV420→RGB565 را پیاده می‌کند | `test/assembly407.c`: `test_full_session`; `test/display407.c`: `test_annexb_aus`, `test_decode_failures`; `test/display_backend407.c` | decode واقعی فریم CarPlay روی RHB و تطبیق ابعاد/فرمت |
| `present_rgb565` | ارائهٔ فریم RGB565 روی LCD | **پ/ش/ف** | framebuffer/درایور LCD واقعی، آدرس/فرمت/ابعاد و همگام‌سازی؛ `display_backend407` کپی RGB565/byte-order/flush را فراهم می‌کند | `test/assembly407.c`: `test_full_session`; `test/display407.c`; `test/display_backend407.c` | نمایش فریم واقعی روی LCD و اندازه‌گیری نرخ/تأخیر |
| `touch_read` | خواندن نمونهٔ خام تاچ (x,y,pressed) | **پ/ش/ف** | کنترلر/ADC تاچ واقعی، جهت/محدودهٔ خام و قطبیت فشار؛ `display_backend407` خواندن رجیستر/ماسک/polarity و نمونهٔ رهاسازی را فراهم می‌کند | `test/assembly407.c`: `test_full_session`, `test_touch_calibration_screen`, `test_display_idle_sleep`; `test/display407.c`; `test/display_backend407.c` | لمس واقعی، صحت مختصات و بیدارشدن از خواب |
| `video_reset` | صفر کردن وضعیت decoder/ویدئو در reset | **پ/ش/ف** | reset واقعی دیکودر/پایپ‌لاین ویدئو؛ اختیاری (no-op اگر نباشد) | `test/assembly407.c`: `test_video_stall_recovery`; `test/display407.c` | reset واقعی پس از توقف ویدئو بدون خروج از CarPlay |
| `video_flush` | flush بافر/صف ویدئو | **پ/ش/ف** | flush واقعی دیکودر/LCD؛ اختیاری | `test/assembly407.c`: `test_video_stall_recovery`; `test/display407.c` | flush واقعی در قطع/بازگشت OEM و بازیابی توقف |
| `backlight` | `platform_backlight`؛ کنترل سطح بک‌لایت | **پ/ش/ف** | PWM/رجیستر/درایور واقعی بک‌لایت؛ سطح ۱..۱۰۰۰ per-mille؛ در صورت درخواست idle لازم است | `test/assembly407.c`: `test_display_idle_sleep`, `test_ambient_backlight`, `test_display_settings_persistence` | کنترل واقعی نور و رفتار dim/off روی پنل |
| `display_time_ms` | زمان‌سنج میلی‌ثانیه‌ای idle و watchdog ویدئو | **پ/ش/ف** | ساعت یکنواخت/واقعی 4.07؛ در صورت نبود، idle مدیر و watchdog خاموش می‌شوند | `test/assembly407.c`: `test_display_idle_sleep`, `test_video_stall_recovery`; `test/display407.c` | زمان‌بندی واقعی تایم‌اوت خواب و توقف فریم |
| `ambient_read` | خواندن نور محیط ۰..۱۰۰۰ برای روشنایی خودکار | **پ/ش/ف** | سنسور نور محیط واقعی/ADC 4.07؛ اجباری فقط وقتی `ambient_min/max` فعال است | `test/assembly407.c`: `test_ambient_backlight`; `test/display407.c`: `test_ambient_backlight`, `test_power_configuration` | مقدار واقعی سنسور و روشنایی متناسب روی RHB |

## ۳. صوت PCM و میکروفون

| callback | نقش | وضعیت | سرویس/دادهٔ واقعی 4.07 | تست میزبان | آزمون فیزیکی |
|---|---|---|---|---|---|
| `pcm_open` | `platform_pcm_open`؛ باز کردن sink خروجی PCM | **پ/ش/ف** | DAC/I2S/PCM واقعی RHB، نرخ/کانال/endian و DMA؛ `audio_backend407` مسیر PCM/ثبات gain/mute و route را فراهم می‌کند | `test/assembly407.c`: `test_full_session`, `test_audio_stall_recovery`, `test_settings_persistence`; `test/media407.c`; `test/audio_backend407.c` | خروجی صدای واقعی CarPlay با نرخ/فرمت Mobile |
| `pcm_write` | نوشتن فریم‌های PCM به sink | **پ/ش/ف** | بافر/DMA و ظرفیت واقعی sink، بازگشت موفق/شکست | `test/assembly407.c`: `test_full_session`, `test_audio_stall_recovery`; `test/media407.c` | پخش پیوسته و اندازه‌گیری underrun/تأخیر |
| `pcm_close` | بستن sink خروجی | **پ/ش/ف** | توقف/بستن تمیز DAC/DMA پس از mute/fade | `test/assembly407.c`: `test_audio_pop_suppression`, `test_full_session` | قطع/بازگشت OEM بدون پاپ یا صدای گیرکرده |
| `mic_open` | باز کردن مسیر ضبط میکروفون | **پ/ش/ف** | ADC/میکروفون واقعی RHB و DMA/format؛ `audio_backend407` انتقال/فریم و config فیلتر/AGC را فراهم می‌کند | `test/assembly407.c`: `test_full_session`, `test_mic_processing_wiring`, `test_mic_highpass_wiring`; `test/media407.c`; `test/audio_backend407.c` | ضبط واقعی میکروفون و صحت کانال/نرخ |
| `mic_read` | خواندن فریم خام میکروفون | **پ/ش/ف** | منبع واقعی دادهٔ میکروفون، اندازه/تایم‌اوت و ترتیب بایت سیمی | `test/assembly407.c`: `test_full_session`, `test_mic_processing_wiring`; `test/media407.c` | ورودی واقعی میکروفون در جلسهٔ CarPlay |
| `mic_close` | بستن مسیر میکروفون | **پ/ش/ف** | توقف/بستن تمیز ADC/DMA | `test/assembly407.c`: `test_full_session`, `test_audio_pop_suppression`; `test/media407.c` | قطع/بازگشت OEM و آزادسازی مسیر |
| `mic_config` | دریافت پیکربندی پیش‌فرض/سخت‌افزاری میکروفون | **پ/ش/ف** | در صورت وجود، callback واقعی پلتفرم برای config میکروفون؛ نبودنش مجاز و پیش‌فرض امن اعمال می‌شود | `test/assembly407.c`: `test_mic_processing_wiring`; `test/media407.c`: `test_mic_processing` | مقدار/پارامترهای واقعی میکروفون RHB |
| `pcm_control` | کنترل mute و gain خروجی (per-mille) | **پ/ش/ف** | کنترل واقعی DAC/codec/mixer برای mute و gain؛ باید در قطع/خطا هم کار کند | `test/assembly407.c`: `test_audio_pop_suppression`, `test_output_settings_persistence`, `test_volume_keys_persistence`, `test_full_session`; `test/media407.c` | fade/mute واقعی، تغییر ولوم و ایمنی پاپ |
| `audio_time_ms` | زمان‌سنج watchdog توقف صدا | **پ/ش/ف** | ساعت یکنواخت واقعی PCM/پلتفرم؛ نبودنش watchdog را خاموش می‌کند | `test/assembly407.c`: `test_audio_stall_recovery`; `test/media407.c`: `test_audio_stall_recovery` | تشخیص توقف واقعی صدا و بازیابی بدون خروج از CarPlay |
| `pcm_control` + `audio_reset` | reset مسیر در watchdog | **پ/ش/ف** | reset واقعی DAC/stream از طریق `audio_reset` و بازگشت gain/mute | `test/assembly407.c`: `test_audio_stall_recovery` | reset واقعی پس از سکوت در RHB |

## ۴. شبکه NCM، هویت Apple و OEM

| callback | نقش | وضعیت | سرویس/دادهٔ واقعی 4.07 | تست میزبان | آزمون فیزیکی |
|---|---|---|---|---|---|
| `net.ncm_bind` | ساخت/فعال‌سازی رابط NCM با نام و MAC محلی | **پ/ش/ف** | پیاده‌سازی واقعی رابط NCM روی USB gadget و شبکهٔ 4.07 | `test/assembly407.c`: `test_full_session`; `test/net407.c` | ساخت رابط NCM واقعی و دیده‌شدن آن توسط آیفون/سیستم |
| `net.ncm_unbind` | حذف رابط NCM قبلی هنگام bind مجدد یا پایان جلسه | **پ/ش/ف** | همان رابط/سرویس NCM واقعی؛ اکنون در `ncm_prepare` مجدد و `jr_net407_shutdown` (شامل `assembly407_shutdown`/بازگشت OEM) صدا زده می‌شود | `test/net407.c` (re-prepare و shutdown); `test/assembly407.c`; `test/ncm407.c` | unbind تمیز هنگام قطع/OEM و عدم باقی‌ماندن رابط قدیمی |
| `net.tcp_listen` | ساخت listener TCP در `rhb_net` | **پ/ش/ف** | پشتهٔ TCP واقعی 4.07 و handle قابل‌بستن/بیدارکردن | `test/assembly407.c`: `test_full_session`; `test/net407.c` | گوش‌دادن واقعی روی شبکهٔ NCM و اتصال آیفون |
| `net.tcp_accept` | پذیرش اتصال TCP | **پ/ش/ف** | پذیرش واقعی و wake/cancel هنگام قطع | `test/assembly407.c`: `test_full_session`; `test/net407.c` | پذیرش اتصال واقعی CarPlay/AllPlay |
| `net.tcp_read` | خواندن از اتصال TCP | **پ/ش/ف** | خواندن واقعی با تایم‌اوت/خطا و عدم بازپخش دادهٔ کهنه | `test/assembly407.c`: `test_full_session`; `test/net407.c` | انتقال واقعی داده و قطع تمیز |
| `net.tcp_write` | نوشتن کامل در TCP | **پ/ش/ف** | نوشتن واقعی و ترتیب/کامل‌بودن بایت‌ها | `test/assembly407.c`: `test_full_session`; `test/net407.c` | نوشتن واقعی و اندازه‌گیری throughput |
| `net.tcp_stop` | توقف اتصال/آزادکردن مسیر | **پ/ش/ف** | توقف واقعی و drain/wake مطابق قرارداد `rhb_net` | `test/net407.c` | توقف/قطع واقعی و بیدارشدن خواندن مسدود |
| `net.tcp_close` | بستن handle (listener/conn) | **پ/ش/ف** | بستن امن handle در provider | `test/assembly407.c`: `test_full_session`; `test/net407.c` | بستن همهٔ handleها در shutdown/OEM بدون نشتی |
| `net.udp_bind` | باز کردن سوکت UDP برای mDNS | **پ/ش/ف** | سوکت UDP واقعی/پشتهٔ شبکهٔ 4.07 | `test/assembly407.c`: `test_full_session`; `test/net407.c` | گوش‌دادن mDNS روی NCM واقعی |
| `net.udp_recv` | دریافت بستهٔ UDP | **پ/ش/ف** | دریافت واقعی با timeout/خطا | `test/net407.c` | دریافت query واقعی mDNS از آیفون |
| `net.udp_reply` | ارسال پاسخ UDP | **پ/ش/ف** | ارسال واقعی پاسخ mDNS | `test/assembly407.c`: `test_full_session`; `test/net407.c` | پاسخ mDNS/کشف سرویس واقعی |
| `net.udp_close` | بستن سوکت UDP | **پ/ش/ف** | آزادسازی واقعی سوکت | `test/assembly407.c`: `test_full_session`; `test/net407.c` | پاک‌سازی واقعی پس از قطع/OEM |
| `signer` | `jr_identity407_signer`؛ ECDSA P-256 روی digest ۳۲ بایتی | **پ/ش/ف** | کلید/گواهی مجاز Apple و امضاکنندهٔ واقعی؛ در کد فعلی فقط callback است | `test/identity407.c`؛ `test/assembly407.c`: `test_full_session` (گواهی/امضاکنندهٔ ساختگی) | احراز هویت واقعی آیفون با گواهی/کلید Apple |
| `bluetooth_get` | خواندن وضعیت بلوتوث فابریک در init/guard | **پ/ش/ف** | رابط واقعی وضعیت BT فابریک RHB (enabled/connected/profile) | `test/oem407.c`: `test_init`, `test_carplay_guard`; `test/assembly407.c`: `test_full_session`, `test_button_integration` | خواندن واقعی وضعیت BT قبل/در طول CarPlay |
| `bluetooth_set` | بازگرداندن/حفظ وضعیت BT فابریک | **پ/ش/ف** | کنترل واقعی ماژول/پروفایل BT فابریک | `test/oem407.c`: `test_return_oem`, `test_return_failures`, `test_audio_retry`; `test/assembly407.c`: `test_full_session` | حفظ BT در خطا/قطع و بازگشت واقعی پروفایل |
| `rear_camera_get` | خواندن انتخاب فعلی دوربین عقب | **پ/ش/ف** | رابط واقعی انتخاب/وضعیت دوربین عقب RHB | `test/oem407.c`: `test_init`; `test/assembly407.c`: `test_full_session` | خواندن واقعی وضعیت دوربین عقب |
| `rear_camera_set` | تغییر/بازگردانی انتخاب دوربین عقب | **پ/ش/ف** | مسیر واقعی سوئیچ دوربین عقب و بازگشت به OEM | `test/oem407.c`: `test_return_oem`, `test_return_failures`; `test/assembly407.c`: `test_full_session`, `test_button_integration` | نمایش/بازگشت واقعی دوربین عقب و عدم تداخل با CarPlay |
| `audio_route_oem` | بازگرداندن مسیر صدا به رادیو/بلوتوث فابریک | **پ/ش/ف** | سوئیچ/میکسر واقعی مسیر صدا به OEM؛ اختیاری ولی برای بازگشت بی‌صدا/درست لازم | `test/oem407.c`: `test_audio_route_handoff`, `test_return_failures`, `test_audio_retry`; `test/assembly407.c`: `test_audio_route_handoff`, `test_oem_audio_retry` | شنیدن مسیر OEM پس از بازگشت و نبود سکوت/پاپ |
| `oem_time_ms` | زمان‌سنج تلاش مجدد مسیر OEM | **پ/ش/ف** | ساعت یکنواخت واقعی؛ نبودنش retry زمان‌بندی‌شده را خاموش می‌کند | `test/assembly407.c`: `test_oem_audio_retry`; `test/oem407.c`: `test_audio_retry` | زمان‌بندی واقعی تلاش مجدد پس از شکست route |

## ۵. ورودی‌ها، ذخیره‌سازی، صفحهٔ کالیبراسیون، پشتیبان‌گیری، دما و USB guard

| callback | نقش | وضعیت | سرویس/دادهٔ واقعی 4.07 | تست میزبان | آزمون فیزیکی |
|---|---|---|---|---|---|
| `button_read` | خواندن کلید فیزیکی OEM/دوربین عقب (1/0/-1) | **پ/ش/ف** | GPIO/ADC/رویداد واقعی کلید؛ debounce/long در `button_read` نیست بلکه در `button407` است | `test/button407.c`؛ `test/assembly407.c`: `test_button_integration`, `test_display_idle_sleep` | فشار واقعی کلید OEM/NAV و بیدارشدن LCD |
| `volume_keys_read` | خواندن bitmask کلیدهای ولوم/قطع صدا | **پ/ش/ف** | GPIO/خط ورودی واقعی کلیدهای ولوم/قطع صدا | `test/volkey407.c`; `test/assembly407.c`: `test_volume_keys_persistence` | فشار واقعی کلیدها و تغییر gain/mute |
| `settings_read` | خواندن بستهٔ تنظیمات ماندگار | **پ/ش/ف** | حافظه/فایل/پارتیشن واقعی 4.07، مسیر/دسترسی/اندازه و رفتار پس از reboot | `test/settings407.c`; `test/assembly407.c`: `test_settings_persistence`, `test_mic_settings_persistence`, `test_output_settings_persistence`, `test_display_settings_persistence` | ذخیره/بازخوانی واقعی پس از خاموش/روشن RHB |
| `settings_write` | نوشتن اتمیک بستهٔ نسخه‌دار | **پ/ش/ف** | همان storage واقعی؛ خطای نوشتن باید امن برگردد | `test/settings407.c`: `test_write_readback`, `test_display_config_persistence`; `test/assembly407.c`: `test_settings_persistence` | نوشتن واقعی و حفظ پایداری در قطع برق |
| `screen_clear` | پاک‌کردن صفحهٔ کالیبراسیون | **پ/ش/ف** | رسم واقعی framebuffer/LCD با رنگ پس‌زمینه | `test/calibration407.c`; `test/assembly407.c`: `test_touch_calibration_screen` | نمایش واقعی صفحهٔ کالیبراسیون روی LCD |
| `screen_fill` | رسم مستطیل/نوار | **پ/ش/ف** | رسم واقعی پرکردن مستطیل در فریم‌بافر | همان تست‌های کالیبراسیون | نسبت‌ها/مقیاس روی پنل واقعی |
| `screen_line` | رسم خط | **پ/ش/ف** | رسم واقعی خط/نشانگر | همان تست‌های کالیبراسیون | خوانایی و ضخامت روی LCD واقعی |
| `screen_circle` | رسم دایره/هدف | **پ/ش/ف** | رسم واقعی دایره | همان تست‌های کالیبراسیون | تطابق هدف با لمس واقعی |
| `screen_text` | نوشتن متن | **پ/ش/ف** | فونت/رندر متن واقعی روی LCD | همان تست‌های کالیبراسیون | خوانایی متن روی پنل RHB |
| `screen_present` | ارائه/فلاش صفحه | **پ/ش/ف** | present/sync واقعی LCD | همان تست‌های کالیبراسیون | دیده‌شدن واقعی صفحه و زمان پاسخ |
| `backup_open_write` | باز کردن فایل پشتیبان برای نوشتن | **پ/ش/ف** | فایل‌سیستم/USB واقعی و مسیر نوشتن‌پذیر | `test/backup407.c`; `test/assembly407.c`: `test_usb_settings_backup_restore`, `test_thermal_auto_backup` | نوشتن واقعی روی USB |
| `backup_write` | نوشتن بستهٔ پشتیبان | **پ/ش/ف** | نوشتن واقعی بایت‌ها/خطای رسانه | همان تست‌های backup | نوشتن واقعی و بررسی checksum روی PC/USB |
| `backup_close_write` | بستن فایل پشتیبان | **پ/ش/ف** | flush/close واقعی فایل | همان تست‌های backup | بستن/ایمن‌سازی فایل روی USB |
| `backup_open_read` | باز کردن فایل پشتیبان برای خواندن | **پ/ش/ف** | فایل واقعی و اندازهٔ اعلامی | `test/backup407.c`; `test/assembly407.c`: `test_usb_settings_backup_restore` | خواندن/بازیابی واقعی از USB |
| `backup_read` | خواندن بایت‌های پشتیبان | **پ/ش/ف** | خواندن واقعی و EOF/خطا | همان تست‌های backup | playbook بازیابی روی RHB |
| `backup_close_read` | بستن فایل پشتیبان | **پ/ش/ف** | بستن واقعی فایل | همان تست‌های backup | آزادسازی فایل/USB پس از بازیابی |
| `thermal_read` | خواندن دمای واقعی به میلی‌درجهٔ سانتی‌گراد | **ن/ش/ف** | سنسور/ADC دمای واقعی 4.07؛ `prepare_thermal` فقط wrapper غیرnull می‌بیند و نبودِ این callback را در init تشخیص نمی‌دهد | `test/thermal407.c`; `test/assembly407.c`: `test_thermal_safe_shutdown`, `test_thermal_auto_backup` | پایش دمای واقعی RHB در بار کاری |
| `thermal_time_ms` | زمان‌سنج نمونه‌برداری/تأیید دما | **ن/ش/ف** | ساعت یکنواخت واقعی؛ نبودنش با wrapper صفر پنهان می‌شود | همان تست‌های thermal | زمان‌بندی واقعی تأیید/هیسترزیس |
| `thermal_shutdown` | سیگنال خاموشی امن سخت‌افزار | **ن/ش/ف** | مسیر واقعی power/ shutdown امن 4.07؛ نبودنش با wrapper پنهان می‌شود | `test/thermal407.c`; `test/assembly407.c`: `test_thermal_safe_shutdown`, `test_thermal_auto_backup` | خاموشی واقعی/ایمن پس از تأیید بحرانی |
| `usb_time_ms` | زمان‌سنج watchdog/retry USB | **ن/ش/ف** | ساعت یکنواخت واقعی؛ wrapper در نبود callback مقدار ۰ می‌دهد ولی init آن را نمی‌فهمد | `test/assembly407.c`: `test_usb_guard_recovery`, `test_usb_guard_clean_detach`; `test/usbguard407.c` | توقف/ریست واقعی با زمان‌سنج RHB |
| `usb_count` | شمارش/تشخیص حضور گوشی | **ن/ش/ف** | شمارش واقعی دستگاه‌های USB/پورت فرانت؛ نبودش با wrapper پنهان می‌شود | `test/assembly407.c`: `test_usb_guard_recovery`; `test/usbguard407.c` | شمارش واقعی با وصل/قطع آیفون |
| `usb_ready` | بررسی آماده‌بودن گوشی برای بازگشایی جلسه | **ن/ش/ف** | آمادگی واقعی enumeration/config گوشی؛ نبودش با wrapper پنهان می‌شود | `test/assembly407.c`: `test_usb_guard_recovery`, `test_usb_guard_clean_detach`; `test/usbguard407.c` | بازگشت واقعی پس از reset/detach |
| `usb_board` | شیء `jr_r8_board_device` برای reset پورت/pull-up در usbguard | **ن/ش/ف** | باید با `jr_r8_board_init` و `struct jr_r8_board_hw` واقعی مقداردهی شود؛ assembly خودش آن را نمی‌سازد و فقط اشاره‌گر را به نگهبان می‌دهد | `test/assembly407.c`: `test_usb_guard_recovery`; `test/r8_board.c` با fake hw | آدرس/رجیستر واقعی R8A66597، PORT0، EP0 و pull-up/drain/host restore روی RHB |

### callbackهای `struct jr_r8_board_hw` (از طریق `usb_board`)

| callback | نقش | وضعیت | سرویس/دادهٔ واقعی 4.07 | تست میزبان | آزمون فیزیکی |
|---|---|---|---|---|---|
| `read16` | خواندن ۱۶ بیتی ترتیب‌دار رجیستر R8 | **پ/ش/ف** | پنجرهٔ فیزیکی رجیستر R8A66597 و barrier/clock | `test/r8_board.c` | خواندن CFG/STATUS واقعی و مقدار `CLOCK|HOST` |
| `write16` | نوشتن ۱۶ بیتی رجیستر R8 | **پ/ش/ف** | همان پنجرهٔ رجیستر و ترتیب دسترسی | `test/r8_board.c` | نوشتن واقعی و کنترل clock/host/role |
| `port0_route` | تأیید مسیر PORT0 برای generation | **پ/ش/ف** | وضعیت واقعی route پورت/سوئیچ USB RHB | `test/r8_board.c`; `test/assembly407.c`: `test_usb_guard_recovery` | تأیید مسیر واقعی جلو/داشبورد برای هر generation |
| `ep0_install` | نصب descriptor/EP0 handler | **پ/ش/ف** | نصب واقعی EP0 در کنترلر و پشتیبانی از set/get descriptor | `test/r8_board.c` | enumeration واقعی آیفون و پاسخ‌های EP0 |
| `pull_up` | فعال/غیرفعال‌کردن pull-up USB | **پ/ش/ف** | خط/رجیستر واقعی pull-up | `test/r8_board.c`; `test/assembly407.c`: `test_usb_guard_recovery` | دیده‌شدن device روی USB واقعی |
| `drain` | تخلیه/توقف gadget پیش از restore | **پ/ش/ف** | drain واقعی endpointها/صف کنترلر | `test/r8_board.c` | drain واقعی در reset/OEM بدون دادهٔ کهنه |
| `host_restore` | بازگشت کنترلر به host/OEM | **پ/ش/ف** | بازنشانی واقعی HCD/host و بازگشت پورت به رادیو | `test/r8_board.c`; `test/assembly407.c`: `test_usb_guard_recovery` | بازگشت واقعی USB به حالت OEM/داشبورد |

## ۶. وابستگی‌های بوت (`struct jr_boot407_interface` در `ops.boot`)

| وابستگی | نقش | وضعیت | داده/سرویس واقعی 4.07 | تست میزبان | آزمون فیزیکی |
|---|---|---|---|---|---|
| `boot.tasks.create` | ساخت task با نام/تابع/prio/stack | **پ/ش/ف** | API واقعی ایجاد تسک/thread در 4.07 با stack/priority معتبر | `test/boot407.c` (stub)؛ `test/start407_real.py` و `test/start407_faults.py` (stub) | ساخت واقعی task در بوت RHB |
| `boot.tasks.wait` | انتظار پایان/رویداد task | **پ/ش/ف** | wait واقعی scheduler 4.07 با timeout/reason | همان تست‌ها | انتظار/بازگشت واقعی scheduler |
| `boot.tasks.destroy_finished` | آزادسازی task پایان‌یافته | **پ/ش/ف** | cleanup واقعی task/stack در 4.07 | همان تست‌ها | پاک‌سازی بدون نشتی در چرخهٔ بوت/خاموشی |
| `boot.tasks.current` | شناسهٔ task جاری | **پ/ش/ف** | current thread/task واقعی سازگار با `j407_scope_current` | همان تست‌ها | تطابق task جاری با scheduler واقعی RHB |
| `boot.allocator.alloc` | تخصیص حافظه برای runtime/CarPlay | **پ/ش/ف** | allocator واقعی/SRAM آزاد 4.07، هم‌ترازی و هم‌زمانی | `test/boot407.c`؛ `test/start407_real.py` | تخصیص واقعی heap/arena بدون تداخل با OEM |
| `boot.allocator.free` | آزادسازی حافظه | **پ/ش/ف** | free واقعی/بازگردانی arena | همان تست‌ها | چرخهٔ تخصیص/آزادسازی در جلسات واقعی |
| `boot.runtime_slots[8]` | آدرس/مقادیر جدول runtime؛ همه باید غیرصفر باشند | **پ/ش/ف** | محتوای تأییدشدهٔ جدول runtime در 4.07؛ در تست‌ها آدرس‌های ساختگی/صفحه‌های stub | `test/boot407.c`؛ `test/start407_faults.py` (خطای slot خالی) | بررسی جدول واقعی حافظهٔ 4.07 |
| `boot.platform_slots[13]` | جدول platform 4.07 | **پ/ش/ف** | محتوای واقعی 13 slot با آدرس‌های تأییدشده 4.07 | همان | مطابقت با باینری/بوت واقعی 4.07 |
| `boot.io_slots[9]` | جدول io 4.07 | **پ/ش/ف** | محتوای واقعی 9 slot با آدرس‌های تأییدشده 4.07 | همان | دسترسی واقعی I/O در 4.07 |
| `boot.gate.admit` | دروازهٔ پذیرش/scope برای mutex/CRYPTO | **پ/ش/ف** | gate واقعی loader/4.07 که task و scope معتبر را تأیید کند | `test/boot407.c`؛ `start407_real`/`faults` با stub | پذیرش واقعی task/scope در بوت RHB |
| `boot.entropy` | منبع entropy سخت‌افزاری دقیقاً n بایت | **پ/ش/ف** | منبع واقعی hardware RNG/entropy 4.07 | `test/boot407.c` (مقدار ثابت)؛ `start407_real` (LCM) | کیفیت/دسترس‌پذیری واقعی entropy |
| `boot.tick_hz` | فرکانس کالیبره‌شدهٔ tick | **پ/ش/ف** | timer واقعی 4.07 و کالیبراسیون آن | تست‌ها مقدار 1000 ثابت | اندازه‌گیری/تأیید کالیبراسیون واقعی |
| `boot.bridge` | اشاره‌گر جدول bridge | **پ/ش/ف** | توسط `assembly407` بازنویسی می‌شود (`copy_boot_interface` آن را NULL و سپس `jr_bridge407_bridge` را قرار می‌دهد)؛ مقدار ورودی provider نادیده گرفته می‌شود | `test/assembly407.c`: `test_full_session` | انتقال واقعی جدول bridge به runtime 4.07 |
| `client`/`front` (آرگومان‌های `cold_start`) | `jr_front_client` و `jr_front_config` شامل link/config descriptor/iface/alt/generation | **پ/ش/ف** | link واقعی CPU0 رادیو↔Garmin و descriptor واقعی پورت فرانت آیفون؛ `start407` این‌ها را اعتبارسنجی می‌کند | `test/start407_real.py`, `test/start407_faults.py` با link/config stub | بازکردن واقعی front carrier و دریافت/ارسال packet روی RHB |

## ۷. فیلدهای غیرcallback مهم برای provider

| فیلد | الزام/رفتار | وضعیت | سرویس واقعی/آزمون فیزیکی |
|---|---|---|---|
| `ctx` | به همهٔ callbackهای `ops` پاس داده می‌شود؛ باید context واقعی provider و پایدار باشد | **پ/ش/ف** | مالکیت/طول عمر provider در boot و shutdown |
| `state_dir` | رشتهٔ غیرخالی؛ به `bridge.table.base.state_dir` منتقل می‌شود | **پ/ش/ف** | مسیر نوشتن‌پذیر/پایدار روی فایل‌سیستم 4.07؛ محل state engine/CarPlay |
| `width, height, fps` | ابعاد/نرخ ویدئو/صفحه؛ `prepare_bridge` باید >0 باشد؛ ابعاد کالیبراسیون هم از این‌ها می‌آید | **پ/ش/ف** | وضوح واقعی LCD RHB و fps قابل پشتیبانی |
| `touch_x_min/x_max/y_min/y_max`, `swap_xy`, `invert_x/y` | محدوده/جهت تاچ؛ `x_max>x_min` و `y_max>y_min` اجباری | **پ/ش/ف** | مقادیر کالیبراسیون واقعی پنل |
| `au_scratch`, `au_scratch_size` | بافر کار AUs؛ وجود و اندازهٔ غیرصفر اجباری | **پ/ش/ف** | بافر واقعی با اندازهٔ کافی برای SPS/PPS/IDR آیفون |
| `backlight_normal/dim`, `idle_dim_ms/off_ms`, `ambient_min/max` | پیکربندی خواب/نور؛ اعتبارسنجی در `display407` | **پ/ش/ف** | مقادیر واقعی پنل/سنسور نور و زمان‌های مورد انتظار |
| `video_stall_ms`, `video_recovery_limit` | فعال‌سازی watchdog ویدئو فقط با زمان‌سنج و مقادیر معتبر | **پ/ش/ف** | آستانهٔ واقعی نرخ فریم RHB |
| `pcm_initial_gain`, `pcm_big_endian`, `pcm_scratch/size` | gain اولیهٔ ۱..۱۰۰۰، endian سخت‌افزاری و بافر PCM اجباری | **پ/ش/ف** | فرمت/بافر واقعی DAC/I2S و gain امن |
| `mic_rate`, `mic_channels`, `mic_timestamp` | اگر تنظیم شوند باید rate 8000..192000 و channels 1..8 باشند؛ timestamp اولیه | **پ/ش/ف** | نرخ/کانال میکروفون واقعی و timestamp RTP |
| `audio_stall_ms`, `audio_recovery_limit` | watchdog صدا با سقف ۱..۳۲ | **پ/ش/ف** | آستانهٔ واقعی توقف صدا |
| `certificate`, `certificate_length`, `signer_ctx` | گواهی غیرNULL/طول غیرصفر و context امضاکننده | **پ/ش/ف** | گواهی/کلید واقعی Apple و محل نگهداری امن |
| `oem_retry_ms`, `oem_retry_limit` | پیکربندی تلاش مجدد مسیر OEM | **پ/ش/ف** | زمان/سقف واقعی قابل قبول برای RHB |
| `button_debounce_ms`, `button_long_ms` | اگر `button_read` باشد اجباری و long>debounce | **پ/ش/ف** | زمان‌های واقعی کلید فیزیکی |
| `volume_debounce_ms`, `volume_step/min_gain/max_gain` | اگر کلیدهای حجم فعال‌اند همه معتبر/اجباری | **پ/ش/ف** | مقادیر واقعی کلیدها و محدودهٔ gain |
| `calibration_timeout_ms`, `calibration_success_ms` | اگر screen callbackها فعال‌اند اجباری/غیرصفر | **پ/ش/ف** | زمان‌های UX واقعی صفحهٔ کالیبراسیون |
| `backup_path` | مسیر اختیاری پشتیبان خودکار دمایی؛ بدون callbackهای backup اثری ندارد | **پ/ش/ف** | مسیر واقعی USB/فایل‌سیستم |
| `thermal_warning_mc`, `thermal_critical_mc`, `thermal_hysteresis_mc`, `thermal_confirm_samples`, `thermal_interval_ms` | اعتبارسنجی آستانه/هیسترزیس/تعداد تأیید در `thermal407` | **پ/ش/ف** | آستانه‌های واقعی سنسور و سیاست خاموشی RHB |
| `usb_slot`, `usb_generation`, `usb_stall_ms`, `usb_retry_ms`, `usb_error_limit`, `usb_max_resets` | `usb_slot` باید ۱ و generation غیرصفر و حدود ۱..۳۲ باشد؛ فقط وقتی usbguard فعال است | **پ/ش/ف** | slot/generation واقعی کنترلر و زمان‌های watchdog روی RHB |

## ۸. شکاف‌های «ناقص» که provider باید مراقب آن‌ها باشد

1. **اعتبارسنجی callbackهای wrapper:** در `prepare_usbguard` و `prepare_thermal`، تابع‌های
   واسط (`platform_usb_*` و `platform_thermal_*`) همیشه غیرNULL هستند؛ بنابراین اگر فقط
   بخشی از فیلدهای usbguard/thermal تنظیم شود و callback اصلی NULL باشد، init می‌تواند
   موفق شود و در زمان اجرا مقدار صفر/شکست بدهد. provider باید همهٔ callbackهای لازم را
   واقعاً مقداردهی کند و در تست‌ها این حالت‌ها را پوشش دهد.
2. **`usb_board`:** `assembly407` شیء `jr_r8_board_device` را نمی‌سازد و `jr_r8_board_init`
   را صدا نمی‌زند؛ provider باید پیش از `jr_assembly407_cold_start` آن را با
   `jr_r8_board_init`، `struct jr_r8_board_hw` واقعی، descriptorها و bridge مقداردهی کند.
3. **`net.ncm_unbind`:** مسیر `jr_net407_shutdown` در `jr_assembly407_shutdown`/بازگشت OEM
   اکنون mDNS و handleها را می‌بندد و `ncm_unbind` را صدا می‌زند؛ بک‌اند واقعی `ncm407`
   نیز روی `jr_device_stream` پیاده شده است. اتصال EP0 کلاس NCM به R8 و اثبات روی
   آیفون/RHB همچنان آزمون فیزیکی لازم دارد.
4. **`audio_config`/`audio_frame`/`audio_reset`:** در `prepare_bridge` وجودشان اجباری نیست؛
   در صورت NULL بودن، callbackهای bridge در زمان اجرا شکست/no-op می‌شوند. provider باید
   مشخص کند کدام مسیر audio پایه را استفاده می‌کند و هر سه را واقعی تأمین کند.
5. **وابستگی‌های خارج از struct:** `client`/`front` (link و descriptor واقعی پورت فرانت)
   آرگومان‌های `cold_start` هستند و در `ops` نیستند؛ provider باید link واقعی CPU0/Garmin
   و descriptor واقعی آیفون را تأمین کند.
6. **`boot.bridge`:** مقدار ورودی provider در `ops.boot.bridge` توسط assembly بازنویسی
   می‌شود؛ provider نباید به آن تکیه کند.
7. **هیچ شاهد فیزیکی:** تمام ردیف‌های `ف` هنوز فقط با fake/تست میزبان یا شبیه‌ساز
   تأیید شده‌اند؛ آزمون فیزیکی RHB/آیفون برای بستن آن‌ها لازم است.
