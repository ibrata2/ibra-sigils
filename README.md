# رموز الأسماء · IBRA SIGILS

يحوّل الأسماء إلى رموز من خطوط ودوائر ومثلثات، ويصمم خطوط عربية بالماوس ويصدّرها TTF.

| النسخة | الوصف | المجلد |
|---|---|---|
| **Lite** | خفيفة، C++ (Win32 + WebView2) تشغّل الواجهة من `web/` | `lite/` |
| **Pro** | نسخة C++ / Qt احترافية (قيد التطوير) | `pro/` |

## البناء
كل دفعة على `main` تبني البرنامج على ويندوز وتنشر الإصدار حسب رقم `VERSION`.

- `web/index.html` — التطبيق نفسه (الأنماط، صانع الخطوط، كاتب ملفات TTF)
- `lite/` — غلاف ويندوز الأصلي
- `installer/lite.iss` — ملف التنصيب (Inno Setup)
- `build/prepare.ps1` — تجهيز ملفات التطبيق بخطوط مدمجة (Readex Pro و Reem Kufi، رخصة OFL)

برمجة وتطوير ابراهيم الخزرجي — https://ibraprogram.netlify.app/ · https://t.me/ibraprogram · TikTok: ibraprogram
