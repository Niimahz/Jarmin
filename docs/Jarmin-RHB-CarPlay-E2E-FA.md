# JARMIN — آزمون سرتاسری CarPlay روی Uconnect 430N RHB

این سند مسیر پذیرش سرتاسری را روی رادیو **Uconnect 430N RHB** با **آیفون واقعی**
مشخص می‌کند: بوت Jarmin، بازگشت سالم به OEM، شناسایی USB آیفون، احراز هویت Apple،
NCM/mDNS، شروع CarPlay، ویدئو/تاچ، صوت، میکروفون و قطع/وصل مجدد.

**وضعیت شاهد فیزیکی:** در این مرحله هیچ اجرای فیزیکی روی RHB یا آیفون واقعی انجام
نشده است. بنابراین در جدول‌های زیر ستون «شاهد فیزیکی» برای همهٔ مراحل **ثبت نشده**
است و هیچ تست میزبان یا شبیه‌ساز به‌جای شاهد سخت‌افزاری گزارش نمی‌شود. تنها پس از
اجرای مراحل روی دستگاه و پر کردن فایل مشاهده‌ها با شاهد غیر‌mock و قابل ردیابی،
`physical=true` خواهد شد.

ابزار ثبت/اعتبارسنجی شاهد و تولید گزارش: `latest/test/rhb_e2e_report.py`؛ آزمون
ابزار: `latest/test/rhb_e2e_test.py`.

## ۰. پیش‌نیازها و محدوده

1. **نسخهٔ هدف:** مبنای انحصاری این آزمون Garmin `4.07` با CPU0 `50.00.07`
   (HWID `1420`) است. رادیوی فیزیکی در بررسی قبلی `50.01.01 / Garmin 5.11`
   گزارش شده بود و آدرس‌های ثابت 4.07 روی 5.11 یکسان نیستند؛ بنابراین تا
   زمانی که دستگاه روی `50.00.07 / 4.07` تأیید نشده، آزمون فیزیکی Jarmin
   انجام نمی‌شود. نتیجهٔ روی 5.11 برای این مرحله پذیرفته نیست و ابزار
   `physical=true` نخواهد داد.
2. **نصب و بازیابی:** بستهٔ `.jrm` و رکورد بوت/اسلات Jarmin باید مطابق
   `docs/Jarmin-Install-Recovery-Strategy-FA.md` ساخته و مسیر بازگشت استوک تأیید شده
   باشد. هیچ فلش فیزیکی بدون مسیر بازیابی تأییدشده انجام نشود.
3. **provider سخت‌افزاری:** callbackهای واقعی RHB باید در provider پلتفرم تأمین شوند
   (طبق `docs/Jarmin-Assembly407-Callbacks-FA.md`). هر callback که با mock پر شده
   باشد، شاهد فیزیکی آن مرحله محسوب نمی‌شود.
4. **فایل‌های احراز هویت Apple:** گواهی/کلید واقعی باید دستی طبق
   `docs/Jarmin-Apple-Auth-Files-FA.md` قرار داده شود؛ کلید یا امضای ساختگی مجاز
   نیست.
5. **پورت داده:** اتصال آیفون باید روی پورت داشبورد (که داده‌پذیری آن بررسی شده)
   انجام شود؛ ادعای داده روی پورت جلو بدون اثبات جداگانه ثبت نشود.
6. **لاگ و مصنوعات:** برای هر مرحله یک فایل لاگ/ضبط/تصویر جدا ذخیره کنید و
   `sha256sum` آن را در فایل مشاهده‌ها بنویسید تا شکست‌ها و موفقیت‌ها قابل ردیابی
   باشند.

## ۱. جدول مراحل: پیاده‌سازی، تأیید میزبان/شبیه‌ساز و شاهد فیزیکی

| # | مرحله | پیاده‌سازی در کد | تأیید در تست میزبان/emulation (physical=false) | شاهد فیزیکی لازم روی RHB/آیفون | وضعیت شاهد فیزیکی |
|---|---|---|---|---|---|
| ۱ | بوت Jarmin | `usb/start407.c`, `usb/boot407.c`, `usb/provider407.c`, `usb/native407.c`, `usb/assembly407.c`, `radio/early_usb.c` | میزبان: `test/boot407.c`, `test/provider407.c`, `test/assembly407.c` (`test_full_session`, `test_boot_only_shutdown`). شبیه‌ساز ARM: `test/start407_real.py`, `test/start407_faults.py`, `test/compare_start407.py` (شروع تا `jr_front_open` با heap و آدرس‌های 4.07)؛ `test/verify_entry407.py` پیوند ELF، ورودی `jr_start407` و حضور ماژول‌های تولیدی را در نقشهٔ پیوند بررسی می‌کند | لاگ سریال/ترمینال واقعی که `jr_start407=0` و ورود به `jr_front_open` را نشان دهد؛ زنده‌ماندن UI و بوت سالم stock در انتخاب stock؛ اثبات نصب بوت‌هوک واقعی 4.07 روی RHB | ثبت نشده |
| ۲ | بازگشت سالم به OEM | `usb/oem407.c`, `usb/assembly407.c`, `usb/bridge407.c`, `usb/display_backend407.c`, `usb/audio_backend407.c`, `radio/early_usb.c` | میزبان: `test/oem407.c`, `test/assembly407.c` (`test_full_session`, `test_button_integration`, `test_audio_pop_suppression`, `test_audio_route_handoff`, `test_oem_audio_retry`, `test_thermal_safe_shutdown`), `test/front_recovery.c`, `test/long_cycle.c`, `test/display_backend407.c`, `test/audio_backend407.c`. شبیه‌ساز بازپخش: `test/replay_chain_arm.py` | لاگ و مشاهدهٔ واقعی بازگشت نمایشگر/UI رادیو، دوربین عقب، بلوتوث فابریک، مسیر صدای OEM و حالت host USB پس از کلید کوتاه/بلند، خطا و قطع آیفون | ثبت نشده |
| ۳ | شناسایی USB آیفون | `usb/r8_board.c`, `usb/r8_usb407.c`, `usb/r8_role.c`, `usb/bridge407.c`, `usb/front_probe.c`, `usb/usb_session.c`, `radio/front_bind.c`, `radio/early_usb.c` | میزبان: `test/r8_board.c`, `test/r8_usb407.c`, `test/bridge407.c`, `test/front_bind.c`, `test/wired_events.c`, `test/long_cycle.c`, `test/assembly407.c` (`test_full_session`, `test_usb_guard_recovery`, `test_usb_guard_clean_detach`) | لاگ واقعی enumeration و descriptor آیفون با VID/PID `05ac:12a8`، تأیید مسیر PORT0/پورت داشبورد و رابط انتخاب‌شده | ثبت نشده |
| ۴ | احراز هویت Apple | `usb/identity407.c`, `usb/apple_auth407.c`, `usb/assembly407.c` | میزبان: `test/identity407.c`, `test/apple_auth407.c`, `test/assembly407.c` (`test_identity_files`, `test_full_session`)؛ قالب‌های P7B و PKCS#8/`pk8` پشتیبانی و با گواهی واقعی `docs/certificate.p7b` آزموده شده‌اند؛ نبود فایل‌ها اکنون بوت OEM را متوقف نمی‌کند و `jr_assembly407_identity_probe` فقط‌خواندنی است؛ بارگذاری کلید واقعی و پذیرش روی آیفون واقعی هنوز آزموده نشده‌اند | بارگذاری گواهی/کلید واقعی Apple، تأیید/اعتماد روی آیفون واقعی، لاگ handshake و امضای ECDSA P-256 روی digest ۳۲ بایتی؛ بدون signer یا گواهی mock | ثبت نشده |
| ۵ | NCM و mDNS | `usb/net407.c`, `usb/ncm407.c`, `usb/bridge407.c`, `usb/assembly407.c` | میزبان: `test/net407.c`, `test/ncm407.c`, `test/assembly407.c` (`test_full_session`) با handleها و stream ساختگی (NTB16، IPv6/NDP، UDP/mDNS، TCP) | دیده‌شدن رابط NCM روی آیفون واقعی، همسایهٔ IPv6، پرسش/پاسخ mDNS و listener/accept واقعی TCP؛ ضبط بسته یا لاگ سریال | ثبت نشده |
| ۶ | شروع CarPlay | `usb/bridge407.c`, `usb/assembly407.c`, `radio/front_bind.c`, `usb/front_probe.c`, `usb/wired_worker.c`, `radio/early_usb.c`؛ موتور provider در `integrated-provider.LAB.o` | میزبان: `test/front_bind.c`, `test/replay_front.c`, `test/front_recovery.c`, `test/bridge407.c`, `test/assembly407.c` (`test_full_session`). شبیه‌ساز: `test/start407_real.py`, `test/replay_chain_arm.py` | نمایش CarPlay روی آیفون واقعی و لاگ گذار مسیر به `CARPLAY` فقط پس از service/auth موفق؛ عکس/ویدئوی صفحه و لاگ سریال | ثبت نشده |
| ۷ | ویدئو و تاچ | `usb/display407.c`, `usb/display_backend407.c`, `usb/bridge407.c`, `usb/assembly407.c` | میزبان: `test/display407.c`, `test/display_backend407.c`, `test/assembly407.c` (`test_full_session`, `test_video_stall_recovery`, `test_touch_calibration_screen`, `test_display_idle_sleep`, `test_ambient_backlight`) با framebuffer/رجیستر/دیکودر ساختگی | نمایش فریم واقعی H.264 روی LCD RHB همراه وضوح/فرمت/نرخ فریم/تأخیر ثبت‌شده، پاسخ لمس و کالیبراسیون واقعی، بازگشت تصویر OEM و کنترل بک‌لایت/خواب | ثبت نشده |
| ۸ | خروجی صوت | `usb/media407.c`, `usb/audio_backend407.c`, `usb/oem407.c`, `usb/assembly407.c` | میزبان: `test/media407.c`, `test/audio_backend407.c`, `test/assembly407.c` (`test_full_session`, `test_audio_pop_suppression`, `test_audio_stall_recovery`, `test_audio_route_handoff`, `test_oem_audio_retry`, `test_output_settings_persistence`, `test_volume_keys_persistence`) با sink/ثبات ساختگی | پخش صدای واقعی CarPlay از بلندگوهای RHB، کنترل gain/mute، نبود صدای پاپ در قطع/OEM و بازگشت مسیر صدا به OEM؛ لاگ/ضبط قابل ردیابی | ثبت نشده |
| ۹ | میکروفون | `usb/media407.c`, `usb/audio_backend407.c`, `usb/assembly407.c` | میزبان: `test/media407.c`, `test/audio_backend407.c`, `test/assembly407.c` (`test_full_session`, `test_mic_processing_wiring`, `test_mic_highpass_wiring`, `test_mic_settings_persistence`) با منبع میکروفون ساختگی | ورود صدای واقعی از میکروفون RHB در جلسهٔ زندهٔ CarPlay (Siri/تماس/یادداشت صوتی)، صحت gain/فیلتر/AGC/endian/timestamp و آزادسازی مسیر در بازگشت OEM | ثبت نشده |
| ۱۰ | قطع و وصل مجدد | `usb/usbguard407.c`, `usb/assembly407.c`, `usb/bridge407.c`, `usb/r8_board.c`, `usb/oem407.c`, `radio/early_usb.c` | میزبان: `test/usbguard407.c`, `test/assembly407.c` (`test_usb_guard_recovery`, `test_usb_guard_clean_detach`), `test/front_recovery.c`, `test/long_cycle.c` (۳۲ چرخهٔ متوالی) | قطع/وصل واقعی و مکرر آیفون در میانهٔ CarPlay؛ بازگشت OEM در زمان قطع، تلاش‌های محدود بدون حلقه، نسل تازه و نبود بستهٔ کهنه پس از اتصال مجدد؛ لاگ و مشاهدهٔ صفحه | ثبت نشده |

### یادداشت مهم دربارهٔ تفکیک شواهد

- **پیاده‌شده:** فایل‌های کد تولیدی در ستون دوم وجود دارند؛ این ستون فقط وجود
  پیاده‌سازی را نشان می‌دهد و اثبات سخت‌افزاری نیست.
- **تأیید میزبان/emulation:** تست‌های `latest/test-host.sh` و شبیه‌سازهای ARM با
  callback/رجیستر/فلش ساختگی اجرا شده‌اند. گزارش آن‌ها `physical=false` است و
  نمی‌تواند جای شاهد RHB/آیفون را بگیرد.
- **شاهد فیزیکی:** فقط مشاهدهٔ مستقیم روی RHB واقعی با آیفون واقعی، همراه با
  مصنوع قابل ردیابی و هش SHA-256 و `mock=false` پذیرفته می‌شود. هیچ mock یا
  شبیه‌سازی نباید در ستون شاهد فیزیکی گزارش شود.
- **هر شکست:** باید با مرحله، زمان، رفتار مورد انتظار، رفتار مشاهده‌شده، قابلیت
  بازتولید، مسیر مصنوع و SHA-256 آن ثبت شود؛ شکست تست میزبان باید جدا از شکست
  سخت‌افزار گزارش شود.

## ۲. روش اجرا و ثبت شاهد

### ۲.۱. ساخت قالب مشاهده‌ها

روی ماشینی که به RHB/آیفون دسترسی دارد (از پوشهٔ `latest`):

```sh
python3 -B test/rhb_e2e_report.py --template rhb-e2e-observations.json
```

سپس برای هر مرحله یکی از وضعیت‌های `not_run` / `pass` / `fail` را با شاهد
فیزیکی پر کنید. نمونهٔ یک شاهد فیزیکی معتبر (برای مرحلهٔ pass):

```json
{
  "kind": "physical",
  "mock": false,
  "timestamp": "2026-01-01T12:00:00Z",
  "summary": "CarPlay UI visible on RHB LCD after auth",
  "artifact": "logs/rhb-carplay-start.log",
  "sha256": "<64-hex-sha256-of-artifact>"
}
```

نمونهٔ یک شکست قابل ردیابی (برای مرحلهٔ fail):

```json
{
  "kind": "physical",
  "mock": false,
  "step": "ncm_mdns",
  "summary": "mDNS PTR reply missing from RHB NCM interface",
  "expected": "mDNS PTR/SRV/TXT reply observed by iPhone",
  "observed": "iPhone sees NCM link but no mDNS reply; capture at t=42s",
  "reproducible": true,
  "artifact": "logs/rhb-mdns-failure.pcap",
  "sha256": "<64-hex-sha256-of-artifact>"
}
```

قواعد اعتبارسنجی ابزار:

- مرحلهٔ `pass` باید حداقل یک شاهد `kind="physical"` و `mock=false` با
  `timestamp`، `summary`، `artifact` و `sha256` معتبر داشته باشد.
- مرحلهٔ `fail` باید حداقل یک رکورد شکست با فیلدهای `step`، `summary`،
  `expected`، `observed`، `artifact`، `sha256`، `reproducible` (بولین)،
  `kind="physical"` و `mock=false` داشته باشد.
- شاهد `host`/`emulation`/`mock` یا `mock=true` نمی‌تواند مرحلهٔ فیزیکی را pass
  کند؛ در صورت وجود، گزارش نامعتبر می‌شود.
- مرحلهٔ `not_run` نباید شاهد یا شکست داشته باشد.
- شناسهٔ مرحلهٔ ناشناخته، دستگاه غیر RHB، HWID نامعتبر یا اطلاعات ناقص آیفون/آزمونگر
  خطا می‌دهد. اگر `garmin_version` برابر ۴۰۷ نباشد، هشدار ثبت می‌شود.

### ۲.۲. تولید گزارش نهایی

```sh
python3 -B test/rhb_e2e_report.py rhb-e2e-observations.json \
  --json rhb-e2e-report.json --markdown rhb-e2e-report.md
```

ابزار فقط با `valid=true`، `garmin_version=407` و حداقل همهٔ مراحل دارای شاهد
فیزیکی معتبر، فیلد `physical=true` را تولید می‌کند. خروجی Markdown جدول خلاصه،
شواهد هر مرحله، شکست‌ها و هشدارها را نشان می‌دهد. اجرای بدون فایل مشاهده‌ها گزارش
پایه با `pending_physical` برای همهٔ مراحل می‌سازد و `physical=false` می‌دهد.

### ۲.۳. ترتیب اجرای آزمون روی RHB

1. پیش‌نیازهای بخش ۰ را بررسی کنید؛ نسخهٔ فریمور و انتخاب stock/Jarmin را ثبت کنید.
2. مرحلهٔ ۱ (بوت Jarmin) و در صورت نیاز بوت stock را ثبت کنید. برای هر لاگ
   `sha256sum` بگیرید.
3. مراحل ۲ تا ۶ را با آیفون واقعی و فایل‌های واقعی Apple انجام دهید؛ پس از هر
   مرحله شاهد را همان لحظه ثبت کنید و در صورت شکست، مشخصات کامل شکست را بنویسید.
4. مراحل ۷ تا ۹ (ویدئو/تاچ، صوت، میکروفون) را در جلسهٔ زندهٔ CarPlay بسنجید؛ برای
   هر کدام لاگ/ضبط/تصویر و در صورت امکان اندازه‌گیری نرخ/تأخیر را ضمیمه کنید.
5. مرحلهٔ ۱۰ را با چند چرخهٔ قطع/وصل مجدد تکرار کنید و هر شکست را با شاهد جدا
   ثبت کنید.
6. فایل مشاهده‌ها را با ابزار اعتبارسنجی/گزارش اجرا کنید و خروجی JSON/Markdown را
   نگه دارید. تا زمانی که همهٔ مراحل `physical_pass` نشده‌اند، پذیرش سرتاسری RHB
   را کامل‌شده اعلام نکنید.

## ۳. مرز شواهد فعلی (خلاصه)

- **پیاده‌سازی:** ماژول‌های تولیدی بوت، OEM، USB/R8، هویت/Apple auth، NCM/mDNS،
  bridge/assembly، نمایشگر/تاچ، صوت/میکروفون و نگهبان USB در مخزن موجودند.
- **آزمون میزبان/emulation:** تست‌های فهرست‌شده در جدول بالا با callback/رجیستر/
  شبکه/صدا/فلش ساختگی و شبیه‌ساز ARM پوشش داده شده‌اند؛ این‌ها فقط شاهد نرم‌افزاری
  هستند و در گزارش با `physical=false` تفکیک می‌شوند.
- **شاهد فیزیکی روی RHB/آیفون واقعی:** هنوز برای هیچ‌یک از ده مرحله ثبت نشده است؛
  مواردی مانند نصب واقعی 4.07، بوت‌لودر/اسلات Jarmin، enumeration و احراز هویت
  واقعی آیفون، NCM/mDNS فیزیکی، نمایش/لمس/صدا/میکروفون واقعی و قطع/وصل مجدد
  تنها با اجرای مراحل بالا روی دستگاه قابل اثبات‌اند.
- **بدون جایگزینی mock:** هیچ خروجی تست میزبان در این سند به‌عنوان شاهد فیزیکی
  گزارش نشده و ابزار نیز آن را به‌عنوان شاهد فیزیکی نمی‌پذیرد.
