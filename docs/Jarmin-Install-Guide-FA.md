# JARMIN 4.07 — راهنمای نصب و بازگشت به OEM

این راهنما فقط برای هدف `50.00.07` / Garmin 4.07 روی Uconnect 430N RHB
(`HWID 1420`) است و بستهٔ تولیدشده با `latest/make-release.sh` را مبنا قرار
می‌دهد. بستهٔ `50.01.01` / Garmin 5.11 مبنای این راهنما نیست.

> وضعیت شواهد: ساخت بسته، اعتبارسنجی میزبان، بررسی پیش از نصب روی USB و
> آزمون‌های `install407` با فلش شبیه‌سازی‌شده پاس هستند، اما **هیچ نصب،
> فلش یا بازگشت فیزیکی روی رادیو RHB هنوز تأیید نشده است**. مراحل این سند
> تا پیش از تکمیل چک‌لیست بخش ۷ آزمایشی هستند و هیچ آدرس فلش، هندسهٔ
> سکتور یا محل بوت‌لودر نباید حدس زده شود.

## ۱. پیش‌نیاز سخت‌افزاری

- رادیو **Uconnect 430N RHB** با **`HWID 1420`**.
- نسخهٔ دستگاه: **CPU0 `50.00.07`** و **Garmin `4.07`**.
- نسخهٔ Garmin/رادیو نباید `50.01.01` / `5.11` باشد؛ بستهٔ هدف جفت
  `garmin_version=407` و `radio_release=500007` را حمل می‌کند.
- یک فلش USB با فرمت **FAT32** برای کپی بسته و فایل‌های همراه.
- provider برد باید `layout` واقعی فلش/اسلات Jarmin و رکورد بوت (
  `jarmin_slot_offset/size`، `boot_record_offset/size` با اندازهٔ حداقل
  ۶۴ بایت، `stock_cpu0_offset/size` و `stock_gcd_offset/size`) و
  callbackهای `package_read`، `flash_read`، `flash_erase` (هم‌تراز با
  سکتور) و `flash_write` را فراهم کند. هیچ آدرسی در `install407` ثابت نیست.
- وضعیت فعلی تصاویر استوک CPU0/GCD روی دستگاه باید با بستهٔ `50.00.07`
  سازگار باشد؛ `jr_install407_validate_stock` قبل از هر نوشتن این تطابق را
  بررسی می‌کند.

### فایل‌ها و خروجی ساخت

خروجی `latest/make-release.sh` در پوشهٔ `release/` شامل فایل‌های زیر است:

| فایل | نقش |
|---|---|
| `jarmin-install-50.00.07.jrm` | بستهٔ نصب ۴.۰۷ (هدر ۱۲۸ بایتی با magic `JRM1` و `flags=0x7` + Jarmin flat + بلاب‌های استوک CPU0/GCD) |
| `jarmin-407.bin` | تصویر flat Jarmin (`jarmin-407.bin` در manifest به‌عنوان `flat_image`) |
| `manifest.json` | manifest نسخه‌دار بسته با CRC32/SHA-256، آدرس بارگذاری/ورود و سیاست بازیابی |
| `VERSION` | نسخه و کامیت ساخت (`version=4.07`، `release=50.00.07`، `commit=<commit>`) |
| `SHA256SUMS` | SHA-256 چهار فایل بسته/flat/manifest/VERSION |
| `jarmin-4.07-release.zip` | بستهٔ قابل انتقال شامل پنج فایل بالا و `SHA256SUMS` |
| `validation/stock_cpu0.bin` | بلاب استوک CPU0 برای اعتبارسنجی میزبان |
| `validation/stock_gcd.bin` | بلاب استوک GCD برای اعتبارسنجی میزبان |
| `validation/install_validate407` | اعتبارسنج میزبان `jr_install407_load_package/validate_stock` |
| `install-readiness.html` | گزارش آمادگی نصب HTML برای GitHub Release (manifest، CRC32/SHA-256 بخش‌ها، نتیجهٔ CI و چک‌لیست فیزیکی) |
| `install-readiness.md` | نسخهٔ Markdown گزارش آمادگی نصب |
| `Jarmin-Install-Guide-FA.md` | همین راهنمای نصب و بازگشت به OEM (کپی‌شده کنار بستهٔ انتشار) |
| `Jarmin-Apple-Auth-Files-FA.md` | راهنمای فایل‌های احراز هویت Apple (`certificate.p7b` و `identity.pk8`) |

فایل‌های `validation/` فقط برای اعتبارسنجی میزبان/بازبینی هستند و داخل
`jarmin-4.07-release.zip` قرار نمی‌گیرند. `make-release.sh` بسته را پیش از
تحویل با `validation/install_validate407` بررسی می‌کند.

### فیلدهای manifest که باید بررسی شوند

`manifest.json` باید این مقادیر را داشته باشد:

- `format`: `jarmin-install-package-v1`
- `release`: `50.00.07` و `garmin_label`: `4.07`
- `hwid`: `1420`، `garmin_version`: `407`، `radio_release`: `500007`
- `package_size`، `package_crc32`، `package_sha256` و `header_crc32`
- `jarmin`: `offset`، `size`، `crc32`، `sha256`، `load_address` و `entry`
- `stock_cpu0` و `stock_gcd`: `offset`، `size`، `crc32` و `sha256`
- `placement.mode`: `sidecar_jarmin_slot` و
  `placement.stock_garmin_load_address`: `0x80100000`
- `recovery.stock_images_untouched_during_install`: `true`،
  `recovery.stock_restore_blobs_included`: `true`،
  `recovery.boot_record_trial_limit`: `3` و `recovery.fallback_slot`: `stock`
- `bundle.format`: `jarmin-release-bundle-v1`، `bundle.version`: `4.07`،
  `bundle.release`: `50.00.07`، `bundle.flat_image`: `jarmin-407.bin` و
  `bundle.commit` برابر کامیت ساخت.

## ۲. کپی بسته روی USB

1. بستهٔ `jarmin-4.07-release.zip` را از خروجی GitHub Release/artifact یا
   ساخت محلی با `latest/make-release.sh` بردارید و باز کنید.
2. در محیط لپ‌تاپ مقادیر `SHA256SUMS` را بررسی کنید:

   ```sh
   sha256sum -c SHA256SUMS
   ```

   (در ویندوز می‌توانید همان مقادیر را با `certutil -hashfile <file> SHA256`
   مقایسه کنید.) خروجی باید برای `jarmin-install-50.00.07.jrm`،
   `jarmin-407.bin`، `manifest.json` و `VERSION` برابر باشد.
3. فلش USB را با **FAT32** فرمت کنید و فایل بسته را با نام دقیق
   `jarmin-install-50.00.07.jrm` در ریشهٔ آن قرار دهید. فایل‌های
   `manifest.json` و `SHA256SUMS` را هم برای بازبینی و ثبت شاهد کنار آن
   نگه دارید.
4. بررسی پیش از نصب فایل را از مسیر `<backup_path>.jrm` با callbackهای
   خواندن USB می‌خواند. پس `backup_path` دستگاه باید روی مسیر پایهٔ همان
   فایل بدون پسوند `.jrm` تنظیم شود (مثلاً `jarmin-install-50.00.07`) تا
   فایل دقیقاً با نام `jarmin-install-50.00.07.jrm` خوانده شود.
5. نام فایل و SHA-256/کامیت را یادداشت کنید، USB را امن خارج کنید و به
   پورت USB پشتیبانی‌شده توسط provider وصل کنید (پروفایل برد slot 0 یعنی
   داشبورد را پیش‌فرض می‌گیرد؛ داده‌پذیری پورت جلو جداگانه ثبت شود).
6. فایل‌های احراز هویت Apple یعنی `certificate.p7b` و `identity.pk8` را بدون
   تبدیل و با همان نام‌ها در پوشهٔ `jarmin/identity/` روی همان حجم/ریشه‌ای که
   callback فایل provider می‌بیند قرار دهید (مسیرهای پیش‌فرض:
   `jarmin/identity/certificate.p7b` و `jarmin/identity/identity.pk8`). اگر
   مسیر دیگری مدنظر است، `identity_certificate_path` و `identity_key_path` را
   در provider تنظیم کنید. قالب `.p7b` (PKCS#7/CMS) و `.pk8` (PKCS#8 DER)
   مستقیماً پشتیبانی می‌شوند و به تبدیل نیاز ندارند؛ `identity.pk8` محرمانه
   است و در بستهٔ عمومی `jarmin-4.07-release.zip` قرار داده نمی‌شود.

## ۳. بررسی پیش از نصب

پیش از هر نوشتن روی فلش داخلی، `jr_assembly407_install_check` را روی
assembly اجرا کنید. این بررسی بدون نمایشگر و بدون فلش کار می‌کند، نقش USB
یا بازگشت OEM را تغییر نمی‌دهد و نتیجه را در وضعیت و رویدادنامه ثبت
می‌کند. باید فایل `.jrm` از طریق callbackهای خواندن USB موجود خوانده شود و
هدر (magic، نسخه، اندازه و CRC32 هدر)، CRC32 هر سه بلاب و جفت نسخهٔ دستگاه
(`HWID 1420`، `407`، `500007`) بررسی شود.

نتیجه و پیام باید یکی از حالت‌های زیر باشد؛ فقط با `ready` اجازهٔ ادامه
دارید:

| نتیجه | پیام | معنا |
|---|---|---|
| OK | `ready` | بسته معتبر است و حاضر به نصب آزمایشی |
| ERR_VERSION | `version-mismatch` | نسخه/جفت نسخه با دستگاه ۴.۰۷ نمی‌خواند |
| ERR_CHECKSUM | `checksum-mismatch` | CRC32 یک بلاب یا بدنه خراب است |
| ERR_PACKAGE | `invalid-package` | magic/هدر/اندازه/بازه‌های بسته نامعتبر است |
| ERR_INCOMPLETE | `incomplete-package` | فایل ناقص یا کوتاه‌تر از بستهٔ اعلام‌شده است |
| ERR_LAYOUT | `layout-mismatch` | اندازه‌ها با layout دستگاه نمی‌خواند |
| ERR_USB | `usb-file-error` | خطای باز/خواندن فایل USB |
| ERR_INPUT | `usb not configured` | مسیر یا callbackهای USB تنظیم نشده‌اند |
| ERR_INPUT | `event log unavailable` | رویدادنامه در دسترس نیست |
| — | `not-checked` / `disabled` / `invalid-input` | هنوز اجرا نشده/غیرفعال/ورودی نامعتبر |

اگر نتیجه `ready` نبود، نصب را شروع نکنید و علت را در رویدادنامه/گزارش
ثبت کنید. بررسی پیش از نصب هیچ فلشی انجام نمی‌دهد و فقط خواندن است.

روی نمایشگر **Install & Recovery** (با نگه‌داشتن هم‌زمان ولوم‌بالا و بی‌صدا
بدون کلید OEM) دکمه‌های لمسی `VERIFY PACKAGE`، `INSTALL / RESTORE STOCK`
(با تأیید دو مرحله‌ای)، `EXPORT REPORT` و `REFRESH` و راهنمای `OEM KEY: EXIT`
هستند. دکمهٔ `EXPORT REPORT` همان گزارش آمادگی را با
`jr_assembly407_install_export` در مسیر `<backup_path>.install` می‌نویسد و
نتیجه/خطا (`REPORT SAVED`، `EXPORT FAILED`، `USB NOT CONFIGURED` یا
`EXPORT UNAVAILABLE`) را روی صفحه نشان می‌دهد و در رویدادنامه ثبت می‌کند،
بدون تغییر نقش USB یا بازگشت OEM.

## ۴. نصب آزمایشی

پیش‌شرط: provider برد باید `layout` واقعی و callbackهای فلش را تأمین کرده و
دستگاه روی **stock 4.07 / CPU0 `50.00.07`** باشد. هیچ ناحیهٔ فلش را بدون
`layout` تأییدشده ننویسید.

1. `jr_install407_init` را با `ops`، `layout` واقعی و دستگاه
   `{hwid=1420, garmin_version=407, radio_release=500007}` فراخوانی کنید.
   خطای `-34` (`ERR_LAYOUT`) یا `-32` (`ERR_VERSION`) را جدی بگیرید.
2. `jr_install407_load_package` را با محدودیت اندازهٔ فایل بسته اجرا کنید.
   این تابع هدر، سازگاری نسخه با دستگاه، عدم هم‌پوشانی و CRC32 هر سه بلاب
   Jarmin/stock_cpu0/stock_gcd را بدون نوشتن فلش بررسی می‌کند.
3. `jr_install407_validate_stock` را اجرا کنید تا CRC32 نواحی فعلی CPU0/GCD
   روی دستگاه با بلاب‌های استوک بسته مقایسه شود؛ در صورت عدم تطابق، نصب
   پیش از هر نوشتنی متوقف می‌شود.
4. `jr_install407_install` را اجرا کنید. نصب **sidecar** است: فقط اسلات
   Jarmin و رکورد بوت trial نوشته می‌شوند و تصاویر استوک Garmin/CPU0 در
   طول نصب تغییر نمی‌کنند (`stock_images_untouched_during_install=true`).
   نوشتن اسلات با read-back CRC و نوشتن رکورد بوت با read-back بررسی
   می‌شود؛ اگر نوشتن رکورد شکست بخورد، رکورد معتبر قبلی بازگردانده می‌شود.
5. دستگاه را ری‌استارت/روشن کنید و `jr_install407_boot_select` را اجرا
   کنید. اگر رکورد بوت، CRC اسلات Jarmin، نسخه و سقف تلاش trial معتبر
   باشند، اسلات Jarmin انتخاب می‌شود؛ وگرنه دستگاه امن به `stock`
   برمی‌گردد. سقف trial برابر `boot_record_trial_limit = 3` تلاش است و پس
   از آن `boot_select` خودکار به `stock` برمی‌گردد.

خطاهای `install407` در بازهٔ `-30..-38` هستند:
`INPUT/PACKAGE/VERSION/CHECKSUM/LAYOUT/IO/VERIFY/RECOVERY/STATE`. هر خطا را
پیش از تلاش دوباره ثبت کنید؛ نصب را تا تأیید بوت سالم، دائمی اعلام نکنید.

## ۵. تأیید پس از بوت سالم

1. پس از بوت trial، بدون ری‌استارت اضافی سالم بودن مسیرهای دستگاه را
   بررسی کنید: نمایشگر/تاچ، USB و احراز هویت آیفون، NCM/mDNS، شروع
   CarPlay، صوت و میکروفون، بلوتوث فابریک، دوربین عقب و بازگشت به OEM.
2. اگر همه‌چیز سالم است `jr_install407_confirm` را اجرا کنید. این تابع
   فقط وقتی CRC اسلات Jarmin هنوز معتبر باشد وضعیت را `confirmed` می‌کند
   و شمارندهٔ تلاش trial را پاک می‌کند؛ در غیر این صورت خطای وضعیت/تأیید
   (`ERR_STATE`/`ERR_VERIFY`) برمی‌گرداند.
3. یک بار دیگر ری‌استارت کنید و مطمئن شوید دستگاه روی Jarmin confirmed
   بوت می‌شود و `boot_select` اسلات Jarmin را برمی‌گرداند.
4. اگر بوت سالم نبود، `confirm` نکنید؛ با `recover_stock(0)` به stock
   برگردید یا اجازه دهید سقف ۳ تلاش trial خودکار به stock برگردد. شاهد
   بوت ناسالم را پیش از هر اقدام بعدی ثبت کنید.

## ۶. بازگشت کامل به استوک با install407

بازگشت به OEM همیشه از رکورد بوت شروع می‌شود و نیازی به حدس زدن آدرس یا
فلش دستی ندارد:

1. `jr_install407_recover_stock(&d, 0)` را اجرا کنید. ابتدا رکورد بوت
   `stock` نوشته/تأیید می‌شود تا حتی در صورت خطای بعدی، دستگاه در بوت بعدی
   روی stock بالا بیاید؛ سپس CRC تصاویر فعلی CPU0/GCD روی دستگاه بررسی
   می‌شود. این فراخوانی idempotent است.
2. اگر تصاویر استوک دستگاه آسیب دیده یا نیاز به بازنویسی کامل دارند،
   `jr_install407_recover_stock(&d, 1)` (`restore_images=1`) را اجرا کنید.
   این تابع بلاب‌های کامل `stock_cpu0` و `stock_gcd` را از همان بستهٔ
   تأییدشده روی نواحی مربوطه erase/write و read-back CRC می‌کند؛
   `stock_restore_blobs_included=true` و `fallback_slot=stock` مبنای این
   بازیابی هستند. در صورت خطای نوشتن، رکورد بوت stock از قبل برقرار است و
   فراخوانی بعدی دوباره قابل اجراست.
3. پس از بازیابی، دستگاه را ری‌استارت کنید و سالم بودن بوت **stock
   50.00.07 / Garmin 4.07** و عملکرد رادیو، بلوتوث، دوربین عقب و USB را
   ثبت کنید. اگر `recover_stock` خطای `ERR_RECOVERY` یا `ERR_IO` داد،
   ابتدا رکورد بوت stock را نگه دارید و خطا را ثبت کنید؛ دستگاه نباید روی
   Jarmin ناقص گیر کند.

## ۷. چک‌لیست آزمون فیزیکی روی رادیو

این چک‌لیست باید روی **Uconnect 430N RHB** واقعی با فلش USB و بستهٔ ساخته‌شده
اجرا شود. تا وقتی همهٔ موارد با شاهد (عکس/لاگ/هش فایل) ثبت نشده‌اند، نصب
را دائمی اعلام نکنید و هیچ فلش دستی خارج از این مسیر انجام ندهید.

- [ ] هویت رادیو و نسخهٔ فعلی ثبت شد: `Uconnect 430N RHB`، `HWID 1420`،
      `50.00.07` و Garmin `4.07` (و نبود `50.01.01`/`5.11`).
- [ ] بسته با `make-release.sh`/خروجی انتشار ساخته یا دریافت شد و نام
      فایل‌ها با جدول بخش ۱ یکی است: `jarmin-install-50.00.07.jrm`،
      `jarmin-407.bin`، `manifest.json`، `VERSION`، `SHA256SUMS` و
      `jarmin-4.07-release.zip`؛ `validation/install_validate407` روی میزبان
      PASS داد.
- [ ] `manifest.json` بررسی شد: `format=jarmin-install-package-v1`،
      `release=50.00.07`، `garmin_label=4.07`، `hwid=1420`،
      `garmin_version=407`، `radio_release=500007`،
      `placement.mode=sidecar_jarmin_slot`،
      `stock_garmin_load_address=0x80100000`،
      `boot_record_trial_limit=3`، `fallback_slot=stock`،
      `bundle.format=jarmin-release-bundle-v1` و `bundle.flat_image=jarmin-407.bin`.
- [ ] `sha256sum -c SHA256SUMS` روی فایل‌های استخراج‌شده PASS شد
      (`certutil -hashfile` معادل در ویندوز ثبت شد) و `VERSION` شامل
      `version=4.07`، `release=50.00.07` و `commit` بود.
- [ ] فلش FAT32 آماده و `jarmin-install-50.00.07.jrm` در ریشهٔ آن قرار
      گرفت؛ `manifest.json` و `SHA256SUMS` هم کنار آن نگه داشته شدند؛
      `backup_path` دستگاه طوری تنظیم شد که مسیر `<backup_path>.jrm` به
      همان فایل برسد.
- [ ] بررسی پیش از نصب روی دستگاه بدون نمایشگر اجرا شد
      (`jr_assembly407_install_check`) و نتیجه/پیام `ready` بود؛ نتیجه در
      رویدادنامه/وضعیت ثبت شد و هیچ نقش USB/OEM تغییر نکرد.
- [ ] `layout` واقعی provider (اسلات Jarmin، رکورد بوت ۶۴ بایتی و نواحی
      استوک CPU0/GCD با هم‌ترازی سکتور) و callbackهای خواندن/نوشتن/پاک‌کردن
      فلش پیش از نصب ثبت شدند؛ هیچ آدرسی حدس زده نشد.
- [ ] `jr_install407_init` و `jr_install407_load_package` و
      `jr_install407_validate_stock` با بستهٔ ۴.۰۷ موفق شدند و خطاها (در
      صورت وجود) با کد `-30..-38` ثبت شدند.
- [ ] `jr_install407_install` اجرا شد؛ فقط اسلات Jarmin و رکورد بوت trial
      نوشته شد و CRC تصاویر استوک CPU0/GCD قبل/بعد یکی بود.
- [ ] پس از ری‌استارت، `jr_install407_boot_select` اسلات Jarmin را انتخاب
      کرد؛ رفتار fallback به stock با خرابی CRC اسلات یا رسیدن به سقف ۳
      تلاش trial نیز مشاهده و ثبت شد.
- [ ] بوت سالم Jarmin تأیید شد: نمایشگر/تاچ، USB و احراز هویت آیفون،
      NCM/mDNS، CarPlay، صوت/میکروفون، بلوتوث فابریک، دوربین عقب و بازگشت
      سالم به OEM همگی ثبت شدند.
- [ ] `jr_install407_confirm` اجرا شد و پس از ری‌استارت دوباره دستگاه روی
      Jarmin confirmed بوت شد.
- [ ] بازیابی کامل استوک آزمایش شد: `jr_install407_recover_stock(&d, 0)` و
      سپس در صورت نیاز `jr_install407_recover_stock(&d, 1)` با
      `restore_images=1` و تأیید CRC بلاب‌های `stock_cpu0`/`stock_gcd`؛
      دستگاه پس از ری‌استارت روی stock 4.07 بوت شد و رادیو/بلوتوث/دوربین
      عقب/USB سالم بودند. اجرای دوبارهٔ بازیابی بی‌اثر/تکرارپذیر بود.
- [ ] آزمون قطع برق/ریست در میانهٔ trial یا پیش از confirm انجام شد و
      دستگاه پس از سقف ۳ تلاش یا در خطای بعدی به stock برگشت.
- [ ] فایل‌های احراز هویت Apple (`certificate.p7b` و `identity.pk8`) در
      `jarmin/identity/` روی حجم/ریشهٔ provider قرار گرفتند و provider با
      `identity_files`/مسیرهای تنظیم‌شده آن‌ها را خواند؛ بارگذاری گواهی P7B و
      کلید PKCS#8 موفق بود و امضای ECDSA در جلسهٔ واقعی آیفون پذیرفته شد.
- [ ] دکمهٔ `EXPORT REPORT` روی صفحهٔ Install & Recovery گزارش
      `<backup_path>.install` را نوشت و پیام/رویداد نتیجه روی صفحه و در
      رویدادنامه ثبت شد؛ VERIFY/INSTALL/RESTORE/REFRESH/OEM و نقش USB تغییر
      نکردند.
- [ ] بستهٔ شاهد نهایی ثبت شد: عکس‌ها/لاگ‌ها، `SHA256SUMS`، CRC32/SHA-256
      بسته و بلاب‌ها، `manifest.json`، `VERSION` (شامل commit)، نسخهٔ نهایی
      دستگاه و نتیجهٔ هر مورد این چک‌لیست.
