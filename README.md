# ویجت J.A.R.V.I.S Gold

یک ویجت سبک ویندوزی برای نمایش لحظه‌ای قیمت طلا، سکه و دلار.

## ویژگی‌ها

- نمایش قیمت طلای ۱۸ عیار، مثقال، اونس، انواع سکه و دلار
- رابط کاربری فارسی و راست‌چین با اعداد فارسی
- ظاهر شفاف و مدرن با سبک J.A.R.V.I.S
- نمایش در پس‌زمینه دسکتاپ، بدون مزاحمت برای پنجره‌ها
- امکان جابه‌جایی ویجت با ماوس و ذخیره خودکار موقعیت
- بروزرسانی خودکار اطلاعات از API
- نمایش اطلاعات قبلی هنگام قطع اینترنت
- پشتیبانی از چند مانیتور و تنظیم مقیاس صفحه
- آیکون در نوار وظیفه برای بروزرسانی، اجرای خودکار و خروج
- ذخیره تنظیمات و آخرین اطلاعات دریافت‌شده روی کامپیوتر

## دانلود

آخرین نسخهٔ برنامه را می‌توانید از صفحهٔ انتشارها دریافت کنید:

[**دانلود آخرین نسخهٔ J.A.R.V.I.S Gold**](https://github.com/JavadEsl77/JARVIS-Gold/releases/latest)

- [مشاهدهٔ همهٔ نسخه‌ها](https://github.com/JavadEsl77/JARVIS-Gold/releases)
- [نسخهٔ 1.0.0](https://github.com/JavadEsl77/JARVIS-Gold/releases/tag/1.0.0)

### نسخهٔ 1.0.0

- [دانلود فایل نصب `setup.exe`](https://github.com/JavadEsl77/JARVIS-Gold/releases/download/1.0.0/setup.exe)
- [دانلود کد منبع (ZIP)](https://github.com/JavadEsl77/JARVIS-Gold/archive/refs/tags/1.0.0.zip)
- [دانلود کد منبع (TAR.GZ)](https://github.com/JavadEsl77/JARVIS-Gold/archive/refs/tags/1.0.0.tar.gz)

`SHA-256: 284B187078A562872AF2C5CA2F30376AD2348600AA0A3E2B88F7EC388FB6FDA7`

## اجرا

این پروژه با C++20 و Win32 ساخته شده و برای اجرا به Visual Studio 2022 و CMake نیاز دارد.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\jarvis_gold.exe
```
