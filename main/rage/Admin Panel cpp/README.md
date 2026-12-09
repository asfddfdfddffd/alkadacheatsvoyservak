# Alkada Admin Panel (C++)

Панель управления ключами для чита. Чистый Win32/GDI+, без сторонних зависимостей.

---

## Формат ключа

```
ALKD-{DUR}-{RAND6}-{SIG6}
```

| Поле | Описание | Пример |
|------|----------|--------|
| `ALKD` | Бренд-префикс | `ALKD` |
| `{DUR}` | Длительность | `1H` `1D` `3D` `7D` `30D` `LIFE` |
| `{RAND6}` | 6 случайных символов (A-Z, 2-9) | `K7X2MQ` |
| `{SIG6}` | FNV-1a HMAC (6 hex символов) | `A3F91C` |

### Примеры ключей
```
ALKD-1H-K7X2MQ-A3F91C    ← 1 час
ALKD-3D-PQNR8V-B72E44    ← 3 дня
ALKD-30D-HMZX4K-CC1F88   ← 30 дней
ALKD-LIFE-VB9K3N-FF00AB  ← Lifetime
```

---

## Сборка

1. Открыть `AlkadaAdmin.sln` в **Visual Studio 2022**
2. Выбрать конфигурацию **Release | x64**
3. `Ctrl+Shift+B` → Build
4. EXE будет в папке `bin\Release\AlkadaAdmin.exe`

---

## База данных ключей

Ключи сохраняются в:
```
%APPDATA%\Alkada\keys.dat
```
Формат: `KEY|DUR|STATUS|NOTE|CREATED|EXP_TS` (pipe-separated)

---

## Совместимость с чит-клиентом

Чит (`LicenseManager.hpp`) принимает все три бренда:
- `RAGE-` — старые ключи
- `KARO-` — панель Python
- `ALKD-` — эта панель ✓

**Общий MASTER_SECRET:** `KAROKOZAN_MASTER_SECRET_KEY_2026_V1`

---

## Функции панели

| Кнопка | Действие |
|--------|---------|
| **Generate Key** | Генерирует новый рандомный ключ |
| **Copy Key** | Копирует сгенерированный ключ |
| **Copy Key** (в таблице) | Копирует выбранный ключ из базы |
| **Delete Key** | Удаляет выбранный ключ из базы |
