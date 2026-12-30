# JARMIN 4.07 — احراز هویت Apple با فایل‌های دستی

این سند قرارداد فایل‌های گواهی و کلید امضای Apple را برای provider هویت مشخص می‌کند.
هیچ کلید یا گواهی ساختگی در کد هاردکد نشده و provider بدون هر دو فایل معتبر فعال نمی‌شود.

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
| گواهی | `jarmin/identity/apple-cert.der` | `certificate_path` |
| کلید خصوصی | `jarmin/identity/apple-key.bin` | `key_path` |

callback `read_file(ctx, path, buffer, cap, length)` مسیر را دقیقاً همان‌طور که
تنظیم شده دریافت می‌کند؛ بنابراین می‌توان فایل‌ها را در پروژه (مسیر نسبی)، حافظهٔ
دستگاه یا USB (مسیر مطلق/حجم‌دار) قرار داد. قرارداد بازگشت: `1` موفق با `*length`،
`0` فایل موجود نیست، `-2` فایل از ظرفیت بزرگ‌تر است و هر منفی دیگر خطای خواندن.

## ۲. فرمت و اعتبارسنجی

- **گواهی:** X.509 DER با ساختار TLV معتبر (سقف ۴۰۹۶ و کف ۳۲ بایت)، یا PEM
  `BEGIN CERTIFICATE` که به DER تبدیل می‌شود، یا متن hex از DER. ساختار DER
  بازگشتی و سه فرزند ریشه (tbsCertificate، signatureAlgorithm، signatureValue)
  بررسی می‌شوند؛ طول نادرست، داده اضافه، تگ نامعتبر یا base64 خراب رد می‌شود.
- **کلید خصوصی:** مقدار ۳۲ بایتی big-endian P-256 (فایل ۳۲ بایتی خام)، ۶۴ رقم hex،
  یا PEM `EC PRIVATE KEY` (SEC1) / `PRIVATE KEY` (PKCS#8) با OID دقیق
  `prime256v1`. طول، ساختار DER، OID منحنی و بازهٔ `1 <= d < n` بررسی می‌شود.
- **امضا:** callback `sign_digest` یک ECDSA P-256 روی digest ۳۲ بایتی با nonce
  قطعی RFC 6979 (HMAC-SHA256) تولید و امضای خام ۶۴ بایتی `r || s` را برمی‌گرداند.
- **خطاهای مشخص:** `ERR_CERT_MISSING`, `ERR_CERT_READ`, `ERR_CERT_SIZE`,
  `ERR_CERT_FORMAT`, `ERR_KEY_MISSING`, `ERR_KEY_READ`, `ERR_KEY_SIZE`,
  `ERR_KEY_FORMAT`, `ERR_KEY_RANGE`. در هر خطا `jr_apple_auth407_identity`
  مقدار `NULL` می‌دهد، state پاک می‌شود و certificate/sign_digest ساختگی ارائه
  نمی‌شود.

## ۳. تأییدشده با فایل‌های نمونه و تست میزبان

- `test/apple_auth407.c` فایل‌های واقعی نمونهٔ `test/identity/apple-cert.hex` و
  `apple-key.hex` را از فایل‌سیستم می‌خواند و callbackهای certificate/sign_digest
  را بررسی می‌کند.
- بردار رسمی RFC 6979 P-256/SHA-256 (پیام `sample`): امضای تولیدشده بایت‌به‌بایت با
  `r` و `s` مرجع برابر است؛ این صحت SHA-256، HMAC، P-256 و RFC 6979 را کنار هم
  می‌سنجد.
- فرمت‌های DER و hex و PEM (گواهی، SEC1 و PKCS#8) و کلید خام ۳۲ بایتی؛ تغییر فقط
  فایل کلید امضای متفاوت می‌دهد (کلید در کد هاردکد نیست).
- مسیرهای پیش‌فرض و مسیرهای سفارشی پروژه/USB؛ نبود فایل، خطای I/O، حجم بیش‌ازحد،
  گواهی خراب/ناقص، PEM خراب، کلید کوتاه/بلند، hex نامعتبر، OID اشتباه و بازهٔ
  نامعتبر (`0` و `>= n`) با کد خطای مجزا.
- اتصال به `assembly407`: بوت با provider فایل‌محور، استفاده از certificate/sign
  همان فایل‌ها و شکست `assembly-identity` در نبود کلید.

## ۴. فقط با آیفون واقعی و جلسهٔ احراز هویت قابل اثبات است

1. اینکه گواهی و کلید واقعی Apple در فرمت/زنجیرهٔ مورد انتظار iPhone پذیرفته
   می‌شوند و امضای ECDSA روی چالش واقعی iAP/AirPlay معتبر است؛
2. تطابق کلید خصوصی با گواهی واقعی (provider فقط فرمت/بازهٔ کلید را اعتبارسنجی
   می‌کند و کلید را با گواهی تطبیق رمزنگاری نمی‌دهد)؛
3. مذاکرهٔ واقعی iAP2/AirPlay/CarPlay، رمزنگاری نشست و رفتار iPhone در خطای
   امضا/گواهی؛
4. محل واقعی قرارگیری فایل‌ها روی حافظهٔ دستگاه/USB و دسترسی پایدار در بوت RHB.
