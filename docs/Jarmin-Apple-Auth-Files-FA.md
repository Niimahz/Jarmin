# JARMIN 4.07 — احراز هویت Apple با فایل‌های دستی

این سند قرارداد فایل‌های گواهی و کلید امضای Apple را برای provider هویت مشخص می‌کند.
هیچ کلید یا گواهی ساختگی در کد هاردکد نشده و provider بدون هر دو فایل معتبر
هویت مجاز ارائه نمی‌دهد. نبود یا خرابی فایل‌های دستی دیگر بوت OEM را متوقف
نمی‌کند: گیرنده با هویت فعال‌نشده بالا می‌آید، callbackهای هویت مقدار
«ناموجود» برمی‌گردانند و مسیر OEM/نمایشگر/USB دست‌نخورده می‌ماند؛ فقط
احراز هویت CarPlay ممکن نیست و علت خطا ثبت و از طریق API خوانده می‌شود.

## ۱. فایل‌ها و قرارداد مسیر

- کد تولیدی: `latest/usb/apple_auth407.h` و `latest/usb/apple_auth407.c`
- اتصال به بوت گیرنده: `latest/usb/assembly407.h` و `latest/usb/assembly407.c`
  (فیلدهای اختیاری `identity_files`، `identity_certificate_path` و
  `identity_key_path` در `struct jr_assembly407_ops`). اگر `identity_files`
  تنظیم شود، گواهی و امضاکننده از فایل‌های دستی تغذیه می‌شوند؛ در غیر این صورت
  رفتار قبلی `certificate`/`signer` حفظ می‌شود.
- تست میزبان: `latest/test/apple_auth407.c` و
  `latest/test/identity/apple-cert.hex` / `apple-key.hex` (فایل‌های نمونه).

مسیرهای پیش‌فرض نسبت به root حافظه/پروژه‌ای که callback فایل فراهم می‌کند:

| نقش | نام پیش‌فرض | قابل تنظیم با |
|---|---|---|
| گواهی | `jarmin/identity/certificate.p7b` | `certificate_path` |
| کلید خصوصی | `jarmin/identity/identity.pk8` | `key_path` |

فایل‌های واقعی Apple را می‌توان بدون تبدیل و با همان نام‌های
`certificate.p7b` و `identity.pk8` در پوشهٔ `jarmin/identity/` روی همان
حجم/ریشه‌ای که callback فایل می‌بیند (مثلاً USB) قرار داد؛ یا با
`identity_certificate_path`/`identity_key_path` به مسیر دیگری اشاره کرد.
کلید خصوصی `identity.pk8` محرمانه است و نباید در مخزن عمومی یا بستهٔ انتشار
عمومی قرار گیرد.

callback `read_file(ctx, path, buffer, cap, length)` مسیر را دقیقاً همان‌طور که
تنظیم شده دریافت می‌کند؛ بنابراین می‌توان فایل‌ها را در پروژه (مسیر نسبی)، حافظهٔ
دستگاه یا USB (مسیر مطلق/حجم‌دار) قرار داد. قرارداد بازگشت: `1` موفق با `*length`،
`0` فایل موجود نیست، `-2` فایل از ظرفیت بزرگ‌تر است و هر منفی دیگر خطای خواندن.

## ۲. فرمت و اعتبارسنجی

- **گواهی:** PKCS#7/CMS با پسوند `.p7b` (ContentInfo با OID
  `1.2.840.113549.1.7.2`، استخراج اولین گواهی X.509 از
  `SignedData.certificates`)، X.509 DER خام، PEM `BEGIN CERTIFICATE` که به
  DER تبدیل می‌شود، یا متن hex از DER. ساختار DER گواهی (سقف ۴۰۹۶ و کف ۳۲
  بایت) و سه فرزند ریشه (tbsCertificate، signatureAlgorithm،
  signatureValue) بررسی می‌شوند؛ طول نادرست، داده اضافه، تگ نامعتبر،
  PKCS#7 ناقص یا base64 خراب رد می‌شود.
- **کلید خصوصی:** مقدار ۳۲ بایتی big-endian P-256 (فایل ۳۲ بایتی خام)، ۶۴ رقم
  hex، DER خام PKCS#8 (فایل `.pk8` استاندارد ۶۷ بایتی) یا SEC1، یا PEM
  `EC PRIVATE KEY` (SEC1) / `PRIVATE KEY` (PKCS#8) با OID دقیق
  `prime256v1`. طول، ساختار DER، OID منحنی و بازهٔ `1 <= d < n` بررسی می‌شود.
- **امضا:** callback `sign_digest` یک ECDSA P-256 روی digest ۳۲ بایتی با nonce
  قطعی RFC 6979 (HMAC-SHA256) تولید و امضای خام ۶۴ بایتی `r || s` را برمی‌گرداند.
- **خطاهای مشخص:** `ERR_CERT_MISSING`, `ERR_CERT_READ`, `ERR_CERT_SIZE`,
  `ERR_CERT_FORMAT`, `ERR_KEY_MISSING`, `ERR_KEY_READ`, `ERR_KEY_SIZE`,
  `ERR_KEY_FORMAT`, `ERR_KEY_RANGE`. در هر خطا `jr_apple_auth407_identity`
  مقدار `NULL` می‌دهد، state پاک می‌شود و certificate/sign_digest ساختگی ارائه
  نمی‌شود.

## ۲.۱. رفتار بوت و تشخیص فقط‌خواندنی در `assembly407`

- در حالت فایل‌محور (`identity_files`)، خطای بارگذاری گواهی/کلید در
  `jr_assembly407_cold_start` دیگر `assembly-identity` را fail نمی‌کند؛ بوت
  OEM کامل می‌شود، `jr_assembly407_identity_loaded()` صفر و
  `jr_assembly407_identity_error()` کد دقیق `JR_APPLE_AUTH407_ERR_*` را
  برمی‌گرداند. callbackهای هویت در جدول bridge همچنان امن هستند ولی
  `protocol_major=0`، `certificate=0` و `sign_digest=0` می‌دهند. در حالت
  گواهی/امضاکنندهٔ خام (`certificate`/`signer`) قرارداد قبلی سخت‌گیرانه حفظ
  شده است.
- `jr_assembly407_identity_probe()` یک بررسی فقط‌خواندنی از فایل‌های تنظیم‌شده
  است: گواهی و کلید را از طریق `identity_files` دوباره می‌خواند و اعتبارسنجی
  می‌کند، بدون تغییر هویت فعال، شروع CarPlay، تغییر نقش USB/نمایشگر/OEM یا
  نوشتن رویدادنامه. خروجی
  `struct jr_assembly407_identity_diagnostic` شامل `configured`، `loaded`،
  `error`، `protocol_major` و `certificate_length` است و در نبود
  `identity_files` مقدار بازگشتی صفر است. حافظهٔ موقت probe پس از هر فراخوانی
  پاک می‌شود.

## ۳. تأییدشده با فایل‌های نمونه و تست میزبان

- `test/apple_auth407.c` فایل‌های واقعی نمونهٔ `test/identity/apple-cert.hex` و
  `apple-key.hex` را از فایل‌سیستم می‌خواند و callbackهای certificate/sign_digest
  را بررسی می‌کند.
- بردار رسمی RFC 6979 P-256/SHA-256 (پیام `sample`): امضای تولیدشده بایت‌به‌بایت با
  `r` و `s` مرجع برابر است؛ این صحت SHA-256، HMAC، P-256 و RFC 6979 را کنار هم
  می‌سنجد.
- فرمت‌های P7B/PKCS#7 و DER خام PKCS#8 (۶۷ بایتی)/SEC1 و DER و hex و PEM
  (گواهی، SEC1 و PKCS#8) و کلید خام ۳۲ بایتی؛ تغییر فقط فایل کلید امضای
  متفاوت می‌دهد (کلید در کد هاردکد نیست).
- فایل گواهی واقعی `docs/certificate.p7b` در تست میزبان CI خوانده و استخراج
  X.509 آن تأیید می‌شود؛ کلید خصوصی `docs/identity.pk8` در صورت وجود محلی با
  همان گواهی آزموده می‌شود و به‌دلیل محرمانه بودن در بستهٔ انتشار عمومی قرار
  نمی‌گیرد.
- مسیرهای پیش‌فرض و مسیرهای سفارشی پروژه/USB؛ نبود فایل، خطای I/O، حجم بیش‌ازحد،
  گواهی خراب/ناقص، PEM خراب، PKCS#7 با OID یا طول خراب، کلید DER خراب، کلید
  کوتاه/بلند، hex نامعتبر، OID اشتباه و بازهٔ نامعتبر (`0` و `>= n`) با کد
  خطای مجزا.
- اتصال به `assembly407`: بوت با provider فایل‌محور، استفاده از certificate/sign
  همان فایل‌ها؛ در نبود کلید بوت OEM کامل می‌شود (`identity_loaded=0`،
  `identity_error=ERR_KEY_MISSING`، callbackهای هویت ناموجود)،
  `jr_assembly407_identity_probe` فقدان کلید و سپس بارگذاری موفق فایل‌های کامل
  را بدون شروع CarPlay/تغییر وضعیت OEM/USB/نمایشگر گزارش می‌دهد و پس از
  برگرداندن کلید، بوت مجدد هویت را فعال می‌کند.
- یک تست میزبان جدید در `test/assembly407.c` (`test_identity_files`) هر دو
  حالت بوت با/بدون کلید، probe فقط‌خواندنی، عدم تغییر شمارنده‌های boot/USB/OEM
  و حالت خام `certificate`/`signer` را پوشش می‌دهد.

## ۴. فقط با آیفون واقعی و جلسهٔ احراز هویت قابل اثبات است

1. اینکه گواهی و کلید واقعی Apple در فرمت/زنجیرهٔ مورد انتظار iPhone پذیرفته
   می‌شوند و امضای ECDSA روی چالش واقعی iAP/AirPlay معتبر است؛
2. تطابق کلید خصوصی با گواهی واقعی (provider فقط فرمت/بازهٔ کلید را اعتبارسنجی
   می‌کند و کلید را با گواهی تطبیق رمزنگاری نمی‌دهد)؛
3. مذاکرهٔ واقعی iAP2/AirPlay/CarPlay، رمزنگاری نشست و رفتار iPhone در خطای
   امضا/گواهی؛
4. محل واقعی قرارگیری فایل‌ها روی حافظهٔ دستگاه/USB و دسترسی پایدار در بوت RHB.
