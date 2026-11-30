<img width="1568" height="1019" alt="image" src="https://github.com/user-attachments/assets/9783d625-2438-46b3-820e-d2c6135851a6" /># ویجت J.A.R.V.I.S Gold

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
- ذخیره تنظیمات و آخرین اطلاعات دریافت‌شده روی کامپیوتر

## دانلود

آخرین نسخهٔ برنامه را می‌توانید از صفحهٔ انتشارها دریافت کنید:

[**دانلود آخرین نسخهٔ J.A.R.V.I.S Gold**](https://github.com/JavadEsl77/JARVIS-Gold/releases/latest)

- [مشاهدهٔ همهٔ نسخه‌ها](https://github.com/JavadEsl77/JARVIS-Gold/releases)
- [نسخهٔ 1.1.0](https://github.com/JavadEsl77/JARVIS-Gold/releases/tag/1.1.0)

### نسخهٔ 1.1.0

- [دانلود فایل نصب `setup.exe`](https://github.com/JavadEsl77/JARVIS-Gold/releases/download/1.1.0/setup.exe)
- [دانلود نسخه لینوکس `AppImage`](https://github.com/JavadEsl77/JARVIS-Gold/releases/download/1.1.0/JARVIS-Gold-1.1.0-x86_64.AppImage)

## اجرا

نسخه ویندوز و لینوکس هر دو از رابط تأییدشدهٔ Qt 6/QML استفاده می‌کنند.

### ویندوز

```powershell
cmake -S . -B build-qt -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:\Qt\6.8.3\mingw_64" -DCMAKE_BUILD_TYPE=Release
cmake --build build-qt -j
build-qt\linux\jarvis-gold.exe
```

### لینوکس

```bash
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux -j
./build-linux/linux/jarvis-gold
```
