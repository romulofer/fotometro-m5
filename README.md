# Fotômetro M5

<p align="center">
  <img src="docs/images/tela-medicao.svg" alt="Fotômetro M5" width="300"/>
  <img src="docs/images/tela-ajuste-rapido.svg" alt="Fotômetro M5" width="300"/>
  <img src="docs/images/tela-menu.svg" alt="Fotômetro M5" width="300"/>
</p>

[Português](#pt) · [Español](#es) · [中文](#zh) · [Русский](#ru) · [हिन्दी](#hi) · [اردو](#ur) · [English](#en)

GitHub: https://github.com/romulofer/fotometro-m5 · Codeberg: https://codeberg.org/legendaryredfox/fotometro-m5

---

<a id="pt"></a>
## Português

O **Fotômetro M5** é um fotômetro de **luz incidente** para fotografia analógica, feito com um M5StickC Plus e um sensor de luz BH1750 (módulo GY-302). Você fixa dois dos três parâmetros de exposição (ISO, abertura, velocidade) e o aparelho calcula o terceiro.

<img src="docs/images/tela-medicao.svg" alt="Tela de medição: ISO 400, f/5.6 e 1/250 calculado" width="300"/>

### Recursos

- Três modos: calcula a velocidade, a abertura ou o ISO.
- Escalas em terços de ponto (ISO 6–6400, f/1–f/32, 30 s–1/4000), com o erro de arredondamento em EV.
- **OVER** / **UNDER** quando o resultado passa do limite da escala.
- Difusor plano (sensor nu) ou domo, cada um com a sua calibração.
- Compensação de −3 a +3 EV, em terços.
- Auto-range do BH1750: de ~0,1 lux até sol direto.
- Ajuste rápido dos valores fixos sem abrir o menu.
- Deep sleep por inatividade (5 a 60 s, ou nunca); ao acordar, a última leitura volta à tela.
- Tela preta e verde, brilho ajustável, rotação automática.
- Textos da tela em inglês ou português (menu LANGUAGE / IDIOMA; vem em inglês).
- Tela de debug com a bateria e o consumo médio em deep sleep.

### Materiais

| Item | Qtd. |
|---|---|
| M5StickC Plus | 1 |
| Módulo GY-302 (BH1750) | 1 |
| Placa perfurada e fios (ou o **Hat DLight** oficial da M5Stack no lugar do GY-302) | — |
| Ou a **PCB própria** (Gerbers prontos para encomendar, pinagem e montagem): [`hardware/placa-sensor`](hardware/placa-sensor/README.md) | — |
| Peças impressas em 3D: **domo difusor** e **suporte para a sapata** da câmera (STL, 3MF e STEP): [`hardware/case`](hardware/case/README.md) | — |
| Resistor de 4,7 kΩ (opcional) | 1 |
| Cabo USB-C | 1 |

### Ligações

Padrão do firmware: GY-302 numa placa própria, no **conector do HAT** do Stick.

| GY-302 | M5StickC Plus |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | G0 |
| SDA | G26 |
| ADDR | GND |

- O ADDR **precisa** ir no GND (endereço 0x23). Solto, o sensor responde em 0x5C e o aparelho mostra `SEM SENSOR`.
- O G0 decide o modo de boot: em nível baixo no reset, o Stick entra em modo de gravação. Por isso ele leva o SCL. O GY-302 já tem pull-ups de 4,7 kΩ; um 4,7 kΩ extra entre G0 e 3V3 é opcional.
- **Hat DLight oficial da M5Stack:** encaixa direto no conector do HAT, sem fios nem solda. Ele usa os pinos ao contrário (SDA G0, SCL G26), mas não é preciso mudar nada: o firmware procura o sensor sozinho no boot.
- Alternativa, a **porta Grove**: VCC → 5 V, GND → GND, SDA → G32, SCL → G33. Também detectada sozinha.

### Compilar e gravar

Com o [PlatformIO](https://platformio.org/):

```sh
pio run -e m5stickc-plus -t upload   # compilar e gravar
pio test -e native                   # testes no PC
```

O binário pronto, `fotometro-m5-vX.Y.Z.bin` (arquivo único, gravado a partir de 0x0), fica nas [releases](https://github.com/romulofer/fotometro-m5/releases):

```sh
esptool.py --chip esp32 write_flash 0x0 fotometro-m5-v0.8.9.bin
```

### Como usar

| Botão | Clique | Longo |
|---|---|---|
| A (frente) | medir | próximo nível de brilho |
| B (lateral) | trocar o parâmetro calculado | abrir o menu |
| PWR (lateral) | ajuste rápido dos valores fixos (A: +1/3, B: −1/3) | 2 s liga, 6 s desliga |

Fique na posição do assunto e aponte o sensor **para a câmera**. Manual completo: [`docs/manual-de-uso.pdf`](docs/manual-de-uso.pdf).

### Calibração

Ao meio-dia, com sol pleno, o resultado deve ficar perto de f/16 com velocidade 1/ISO (EV100 ≈ 15). Ajuste o item `CALIB` de cada difusor no menu e compare com um fotômetro de referência.

### Apoie o projeto

- **Pix** (doações do Brasil), chave: `rsendoromulo@gmail.com`
- **Buy Me a Coffee:** https://buymeacoffee.com/legendaryredfox

Os dois QR codes também aparecem no aparelho, no menu `APOIE`.

### Licença

Código (firmware, testes, scripts): **MIT**. Hardware, documentação e imagens: **CC BY 4.0**. Pode usar, modificar e redistribuir à vontade, inclusive comercialmente, desde que cite o autor. Dependências: veja [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

Como citar:

```
Fotômetro M5 — Rômulo Fernandes Evangelista
https://github.com/romulofer/fotometro-m5
```

---

<a id="es"></a>
## Español

**Fotômetro M5** es un fotómetro de **luz incidente** para fotografía analógica, hecho con un M5StickC Plus y un sensor de luz BH1750 (módulo GY-302). Fijas dos de los tres parámetros de exposición (ISO, diafragma, velocidad) y el aparato calcula el tercero.

<img src="docs/images/tela-medicao.svg" alt="Pantalla de medición: ISO 400, f/5.6 y 1/250 calculado" width="300"/>

### Características

- Tres modos: calcula la velocidad, el diafragma o el ISO.
- Escalas en tercios de paso (ISO 6–6400, f/1–f/32, 30 s–1/4000), con el error de redondeo en EV.
- **OVER** / **UNDER** cuando el resultado sale del límite de la escala.
- Difusor plano (sensor desnudo) o domo, cada uno con su calibración.
- Compensación de −3 a +3 EV, en tercios.
- Auto-rango del BH1750: desde ~0,1 lux hasta sol directo.
- Ajuste rápido de los valores fijos sin abrir el menú.
- Deep sleep por inactividad (5 a 60 s, o nunca); al despertar, la última lectura vuelve a la pantalla.
- Pantalla negra y verde, brillo ajustable, rotación automática.
- Textos de pantalla en inglés o portugués (menú LANGUAGE; viene en inglés).
- Pantalla de depuración con la batería y el consumo medio en deep sleep.

### Materiales

| Pieza | Cant. |
|---|---|
| M5StickC Plus | 1 |
| Módulo GY-302 (BH1750) | 1 |
| Placa perforada y cables (o el **Hat DLight** oficial de M5Stack en lugar del GY-302) | — |
| O la **PCB propia** (Gerbers listos para pedir, pines y montaje): [`hardware/placa-sensor`](hardware/placa-sensor/README.md) | — |
| Piezas impresas en 3D: **domo difusor** y **soporte para la zapata** de la cámara (STL, 3MF y STEP): [`hardware/case`](hardware/case/README.md) | — |
| Resistencia de 4,7 kΩ (opcional) | 1 |
| Cable USB-C | 1 |

### Conexiones

Por defecto, el firmware usa un GY-302 en una placa propia, en el **conector HAT** del Stick.

| GY-302 | M5StickC Plus |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | G0 |
| SDA | G26 |
| ADDR | GND |

- ADDR **debe** ir a GND (dirección 0x23). Suelto, el sensor responde en 0x5C y el aparato muestra `SEM SENSOR` ("sin sensor").
- G0 decide el modo de arranque: en nivel bajo al reiniciar, el Stick entra en modo de grabación. Por eso lleva SCL. El GY-302 ya trae pull-ups de 4,7 kΩ; una resistencia extra de 4,7 kΩ entre G0 y 3V3 es opcional.
- **Hat DLight oficial de M5Stack:** se encaja directamente en el conector HAT, sin cables ni soldadura. Usa los pines al revés (SDA G0, SCL G26), pero no hay que cambiar nada: el firmware busca el sensor solo al arrancar.
- Alternativa, el **puerto Grove**: VCC → 5 V, GND → GND, SDA → G32, SCL → G33. También se detecta solo.

### Compilar y grabar

Con [PlatformIO](https://platformio.org/):

```sh
pio run -e m5stickc-plus -t upload   # compilar y grabar
pio test -e native                   # pruebas en el PC
```

El binario listo, `fotometro-m5-vX.Y.Z.bin` (archivo único, se graba desde 0x0), está en las [releases](https://github.com/romulofer/fotometro-m5/releases):

```sh
esptool.py --chip esp32 write_flash 0x0 fotometro-m5-v0.8.9.bin
```

### Uso

| Botón | Clic | Largo |
|---|---|---|
| A (frente) | medir | siguiente nivel de brillo |
| B (lateral) | cambiar el parámetro calculado | abrir el menú |
| PWR (lateral) | ajuste rápido de los valores fijos (A: +1/3, B: −1/3) | 2 s enciende, 6 s apaga |

Colócate en la posición del sujeto y apunta el sensor **hacia la cámara**. Manual completo (en portugués): [`docs/manual-de-uso.pdf`](docs/manual-de-uso.pdf).

### Calibración

A mediodía, con sol pleno, el resultado debe quedar cerca de f/16 con velocidad 1/ISO (EV100 ≈ 15). Ajusta el ítem `CALIB` de cada difusor en el menú y compara con un fotómetro de referencia.

### Apoya el proyecto

- **Buy Me a Coffee:** https://buymeacoffee.com/legendaryredfox
- **Pix** (solo para donaciones desde Brasil), clave: `rsendoromulo@gmail.com`

Los dos códigos QR también aparecen en el aparato, en el menú `APOIE`.

### Licencia

Código (firmware, pruebas, scripts): **MIT**. Hardware, documentación e imágenes: **CC BY 4.0**. Puedes usar, modificar y redistribuir libremente, incluso con fines comerciales, siempre que cites al autor. Dependencias: ver [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

Cómo citar:

```
Fotômetro M5 — Rômulo Fernandes Evangelista
https://github.com/romulofer/fotometro-m5
```

---

<a id="zh"></a>
## 中文

**Fotômetro M5** 是一款用于胶片摄影的**入射式测光表**，由 M5StickC Plus 和 BH1750 光照传感器（GY-302 模块）制成。你固定三个曝光参数（ISO、光圈、快门）中的两个，测光表计算第三个。

<img src="docs/images/tela-medicao.svg" alt="测光界面：ISO 400、f/5.6，计算出 1/250" width="300"/>

### 功能

- 三种模式：计算快门、光圈或 ISO。
- 1/3 档刻度（ISO 6–6400、f/1–f/32、30 秒–1/4000），并显示取整误差（EV）。
- 结果超出刻度范围时显示 **OVER** / **UNDER**。
- 平面（裸传感器）或球形扩散罩，各自独立校准。
- 曝光补偿 −3 到 +3 EV，步进 1/3。
- BH1750 自动量程：从约 0.1 lux 到直射阳光。
- 无需进入菜单即可快速调整固定值。
- 无操作时进入深度睡眠（5 到 60 秒，或从不）；唤醒后显示上一次读数。
- 黑底绿字界面，亮度可调，自动旋转。
- 屏幕文字可选英语或葡萄牙语（菜单 LANGUAGE；默认英语）。
- 调试界面显示电池状态和深度睡眠的平均电流。

### 材料

| 物品 | 数量 |
|---|---|
| M5StickC Plus | 1 |
| GY-302 模块（BH1750） | 1 |
| 洞洞板和导线（或用 M5Stack 官方 **Hat DLight** 代替 GY-302） | — |
| 或使用**自制 PCB**（可直接下单的 Gerber、引脚和组装说明）：[`hardware/placa-sensor`](hardware/placa-sensor/README.md) | — |
| 3D 打印件：**漫射罩**和相机**冷靴支架**（STL、3MF 和 STEP）：[`hardware/case`](hardware/case/README.md) | — |
| 4.7 kΩ 电阻（可选） | 1 |
| USB-C 线 | 1 |

### 接线

固件默认使用焊在自制小板上的 GY-302，接在 Stick 的 **HAT 接口**。

| GY-302 | M5StickC Plus |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | G0 |
| SDA | G26 |
| ADDR | GND |

- ADDR **必须**接 GND（地址 0x23）。悬空时传感器响应地址 0x5C，设备显示 `SEM SENSOR`（"无传感器"）。
- G0 决定启动模式：复位时为低电平，Stick 会进入下载模式。因此 G0 接 SCL。GY-302 板上已有 4.7 kΩ 上拉电阻；在 G0 和 3V3 之间再加一个 4.7 kΩ 电阻是可选的。
- **M5Stack 官方 Hat DLight：** 直接插在 HAT 接口上，无需接线或焊接。它的引脚顺序相反（SDA G0，SCL G26），但无需任何修改：固件在启动时会自动查找传感器。
- 另一种方式是 **Grove 接口**：VCC → 5 V，GND → GND，SDA → G32，SCL → G33。同样会被自动检测。

### 编译和烧录

使用 [PlatformIO](https://platformio.org/)：

```sh
pio run -e m5stickc-plus -t upload   # 编译并烧录
pio test -e native                   # 在电脑上运行测试
```

现成的合并固件 `fotometro-m5-vX.Y.Z.bin`（单个文件，从 0x0 开始烧录）可在 [releases](https://github.com/romulofer/fotometro-m5/releases) 下载：

```sh
esptool.py --chip esp32 write_flash 0x0 fotometro-m5-v0.8.9.bin
```

### 使用方法

| 按键 | 短按 | 长按 |
|---|---|---|
| A（正面） | 测光 | 下一档亮度 |
| B（侧面） | 切换计算的参数 | 打开菜单 |
| PWR（侧面） | 快速调整固定值（A：+1/3，B：−1/3） | 2 秒开机，6 秒关机 |

站在被摄体的位置，把传感器**对准相机**。完整说明书（葡萄牙语）：[`docs/manual-de-uso.pdf`](docs/manual-de-uso.pdf)。

### 校准

正午晴天阳光直射时，结果应接近 f/16、快门 1/ISO（EV100 ≈ 15）。在菜单中调整每种扩散罩的 `CALIB` 项，并与参考测光表比较。

### 支持本项目

- **Buy Me a Coffee：** https://buymeacoffee.com/legendaryredfox
- **Pix**（仅限巴西境内捐款），密钥：`rsendoromulo@gmail.com`

这两个二维码也显示在设备菜单 `APOIE` 中。

### 许可证

代码（固件、测试、脚本）：**MIT**。硬件、文档和图片：**CC BY 4.0**。可以自由使用、修改和再分发，包括商业用途，但须注明作者。依赖项：见 [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)。

引用方式：

```
Fotômetro M5 — Rômulo Fernandes Evangelista
https://github.com/romulofer/fotometro-m5
```

---

<a id="ru"></a>
## Русский

**Fotômetro M5** — экспонометр **падающего света** для плёночной фотографии на базе M5StickC Plus и датчика освещённости BH1750 (модуль GY-302). Вы задаёте два из трёх параметров экспозиции (ISO, диафрагму, выдержку), а прибор вычисляет третий.

<img src="docs/images/tela-medicao.svg" alt="Экран замера: ISO 400, f/5.6 и вычисленная выдержка 1/250" width="300"/>

### Возможности

- Три режима: вычисление выдержки, диафрагмы или ISO.
- Шкалы с шагом 1/3 ступени (ISO 6–6400, f/1–f/32, 30 с–1/4000) с ошибкой округления в EV.
- **OVER** / **UNDER**, когда результат выходит за пределы шкалы.
- Плоский рассеиватель (открытый датчик) или купол, у каждого своя калибровка.
- Экспокоррекция от −3 до +3 EV с шагом 1/3.
- Автодиапазон BH1750: от ~0,1 лк до прямого солнца.
- Быстрая настройка фиксированных значений без входа в меню.
- Глубокий сон при бездействии (от 5 до 60 с или никогда); после пробуждения на экране последний замер.
- Чёрно-зелёный экран, регулируемая яркость, автоповорот.
- Надписи на экране на английском или португальском (меню LANGUAGE; по умолчанию английский).
- Отладочный экран с данными батареи и средним током во сне.

### Материалы

| Деталь | Кол-во |
|---|---|
| M5StickC Plus | 1 |
| Модуль GY-302 (BH1750) | 1 |
| Макетная плата и провода (или официальный **Hat DLight** от M5Stack вместо GY-302) | — |
| Или **своя печатная плата** (готовые Gerber-файлы для заказа, распиновка и сборка): [`hardware/placa-sensor`](hardware/placa-sensor/README.md) | — |
| Детали для 3D-печати: **рассеивающий купол** и **крепление на башмак** камеры (STL, 3MF и STEP): [`hardware/case`](hardware/case/README.md) | — |
| Резистор 4,7 кОм (по желанию) | 1 |
| Кабель USB-C | 1 |

### Подключение

По умолчанию прошивка рассчитана на GY-302 на самодельной плате, подключённой к **разъёму HAT** на Stick.

| GY-302 | M5StickC Plus |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | G0 |
| SDA | G26 |
| ADDR | GND |

- ADDR **обязательно** подключить к GND (адрес 0x23). Если он не подключён, датчик отвечает по адресу 0x5C, и прибор показывает `SEM SENSOR` («нет датчика»).
- G0 определяет режим загрузки: при низком уровне в момент сброса Stick переходит в режим прошивки. Поэтому на G0 идёт SCL. На GY-302 уже есть подтягивающие резисторы 4,7 кОм; дополнительный резистор 4,7 кОм между G0 и 3V3 необязателен.
- **Официальный Hat DLight от M5Stack:** вставляется прямо в разъём HAT, без проводов и пайки. У него выводы наоборот (SDA G0, SCL G26), но менять ничего не нужно: прошивка сама находит датчик при запуске.
- Альтернатива — **порт Grove**: VCC → 5 В, GND → GND, SDA → G32, SCL → G33. Тоже определяется автоматически.

### Сборка и прошивка

С помощью [PlatformIO](https://platformio.org/):

```sh
pio run -e m5stickc-plus -t upload   # собрать и прошить
pio test -e native                   # тесты на компьютере
```

Готовый единый образ `fotometro-m5-vX.Y.Z.bin` (записывается с адреса 0x0) есть на странице [releases](https://github.com/romulofer/fotometro-m5/releases):

```sh
esptool.py --chip esp32 write_flash 0x0 fotometro-m5-v0.8.9.bin
```

### Использование

| Кнопка | Нажатие | Долгое нажатие |
|---|---|---|
| A (спереди) | замер | следующий уровень яркости |
| B (сбоку) | сменить вычисляемый параметр | открыть меню |
| PWR (сбоку) | быстрая настройка фиксированных значений (A: +1/3, B: −1/3) | 2 с — включить, 6 с — выключить |

Встаньте на место объекта съёмки и направьте датчик **на камеру**. Полное руководство (на португальском): [`docs/manual-de-uso.pdf`](docs/manual-de-uso.pdf).

### Калибровка

В полдень при ярком солнце результат должен быть близок к f/16 при выдержке 1/ISO (EV100 ≈ 15). Настройте пункт `CALIB` для каждого рассеивателя в меню и сравните с эталонным экспонометром.

### Поддержать проект

- **Buy Me a Coffee:** https://buymeacoffee.com/legendaryredfox
- **Pix** (только для пожертвований из Бразилии), ключ: `rsendoromulo@gmail.com`

Оба QR-кода также показаны на приборе, в меню `APOIE`.

### Лицензия

Код (прошивка, тесты, скрипты): **MIT**. Аппаратная часть, документация и изображения: **CC BY 4.0**. Можно свободно использовать, изменять и распространять, в том числе в коммерческих целях, с указанием автора. Зависимости: см. [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

Как цитировать:

```
Fotômetro M5 — Rômulo Fernandes Evangelista
https://github.com/romulofer/fotometro-m5
```

---

<a id="hi"></a>
## हिन्दी

**Fotômetro M5** फ़िल्म फ़ोटोग्राफ़ी के लिए एक **आपतित प्रकाश (incident light)** मीटर है, जो M5StickC Plus और BH1750 प्रकाश सेंसर (GY-302 मॉड्यूल) से बना है। आप एक्सपोज़र के तीन मानों (ISO, अपर्चर, शटर स्पीड) में से दो तय करते हैं और मीटर तीसरा मान निकालता है।

<img src="docs/images/tela-medicao.svg" alt="मापन स्क्रीन: ISO 400, f/5.6 और गणना की गई 1/250" width="300"/>

### विशेषताएँ

- तीन मोड: शटर स्पीड, अपर्चर या ISO की गणना।
- 1/3 स्टॉप के पैमाने (ISO 6–6400, f/1–f/32, 30 सेकंड–1/4000), साथ में EV में राउंडिंग त्रुटि।
- परिणाम पैमाने की सीमा से बाहर जाने पर **OVER** / **UNDER**।
- समतल डिफ़्यूज़र (खुला सेंसर) या डोम, दोनों का अलग कैलिब्रेशन।
- −3 से +3 EV तक एक्सपोज़र कंपेंसेशन, 1/3 के चरणों में।
- BH1750 ऑटो-रेंज: लगभग 0.1 lux से सीधी धूप तक।
- मेनू खोले बिना तय मानों को जल्दी बदलना।
- निष्क्रियता पर डीप स्लीप (5 से 60 सेकंड, या कभी नहीं); जागने पर पिछली रीडिंग स्क्रीन पर लौटती है।
- काली और हरी स्क्रीन, समायोज्य चमक, स्वचालित घुमाव।
- स्क्रीन के शब्द अंग्रेज़ी या पुर्तगाली में (मेनू LANGUAGE; डिफ़ॉल्ट अंग्रेज़ी)।
- डीबग स्क्रीन पर बैटरी की जानकारी और डीप स्लीप में औसत करंट।

### सामग्री

| वस्तु | संख्या |
|---|---|
| M5StickC Plus | 1 |
| GY-302 मॉड्यूल (BH1750) | 1 |
| परफ़ बोर्ड और तार (या GY-302 की जगह M5Stack का आधिकारिक **Hat DLight**) | — |
| या **अपना PCB** (ऑर्डर के लिए तैयार Gerber, पिन और असेंबली): [`hardware/placa-sensor`](hardware/placa-sensor/README.md) | — |
| 3D प्रिंट वाले हिस्से: **डिफ़्यूज़र डोम** और कैमरे के **कोल्ड शू के लिए स्टैंड** (STL, 3MF और STEP): [`hardware/case`](hardware/case/README.md) | — |
| 4.7 kΩ रेज़िस्टर (वैकल्पिक) | 1 |
| USB-C केबल | 1 |

### कनेक्शन

फ़र्मवेयर डिफ़ॉल्ट रूप से अपने बोर्ड पर लगे GY-302 को Stick के **HAT कनेक्टर** से जोड़कर इस्तेमाल करता है।

| GY-302 | M5StickC Plus |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | G0 |
| SDA | G26 |
| ADDR | GND |

- ADDR को GND से जोड़ना **ज़रूरी** है (पता 0x23)। खुला छोड़ने पर सेंसर 0x5C पर जवाब देता है और डिवाइस `SEM SENSOR` ("सेंसर नहीं") दिखाता है।
- G0 बूट मोड तय करता है: रीसेट के समय लो होने पर Stick फ़्लैशिंग मोड में चला जाता है। इसलिए G0 पर SCL जाता है। GY-302 पर पहले से 4.7 kΩ पुल-अप हैं; G0 और 3V3 के बीच एक अतिरिक्त 4.7 kΩ रेज़िस्टर वैकल्पिक है।
- **M5Stack का आधिकारिक Hat DLight:** सीधे HAT कनेक्टर में लगता है, बिना तार या सोल्डर के। इसके पिन उल्टे हैं (SDA G0, SCL G26), पर कुछ बदलने की ज़रूरत नहीं: फ़र्मवेयर चालू होते समय सेंसर को ख़ुद ढूँढ लेता है।
- विकल्प के रूप में **Grove पोर्ट**: VCC → 5 V, GND → GND, SDA → G32, SCL → G33। यह भी अपने-आप पहचाना जाता है।

### कंपाइल और फ़्लैश

[PlatformIO](https://platformio.org/) के साथ:

```sh
pio run -e m5stickc-plus -t upload   # कंपाइल और फ़्लैश
pio test -e native                   # कंप्यूटर पर टेस्ट
```

तैयार संयुक्त फ़ाइल `fotometro-m5-vX.Y.Z.bin` (0x0 से फ़्लैश की जाती है) [releases](https://github.com/romulofer/fotometro-m5/releases) में मिलती है:

```sh
esptool.py --chip esp32 write_flash 0x0 fotometro-m5-v0.8.9.bin
```

### उपयोग

| बटन | क्लिक | लंबा दबाना |
|---|---|---|
| A (सामने) | मापना | चमक का अगला स्तर |
| B (बगल में) | गणना वाला मान बदलना | मेनू खोलना |
| PWR (बगल में) | तय मानों में तुरंत बदलाव (A: +1/3, B: −1/3) | 2 सेकंड चालू, 6 सेकंड बंद |

विषय की जगह पर खड़े हों और सेंसर को **कैमरे की ओर** रखें। पूरी पुस्तिका (पुर्तगाली में): [`docs/manual-de-uso.pdf`](docs/manual-de-uso.pdf)।

### कैलिब्रेशन

दोपहर की तेज़ धूप में परिणाम f/16 और शटर 1/ISO के आसपास होना चाहिए (EV100 ≈ 15)। मेनू में हर डिफ़्यूज़र का `CALIB` मान समायोजित करें और किसी संदर्भ लाइट मीटर से तुलना करें।

### प्रोजेक्ट का समर्थन करें

- **Buy Me a Coffee:** https://buymeacoffee.com/legendaryredfox
- **Pix** (केवल ब्राज़ील से दान के लिए), कुंजी: `rsendoromulo@gmail.com`

दोनों QR कोड डिवाइस के `APOIE` मेनू में भी दिखते हैं।

### लाइसेंस

कोड (फ़र्मवेयर, टेस्ट, स्क्रिप्ट): **MIT**। हार्डवेयर, दस्तावेज़ और चित्र: **CC BY 4.0**। लेखक का नाम देते हुए इसे व्यावसायिक उपयोग सहित किसी भी तरह इस्तेमाल, संशोधित और पुनर्वितरित किया जा सकता है। निर्भरताएँ: [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) देखें।

उद्धरण कैसे दें:

```
Fotômetro M5 — Rômulo Fernandes Evangelista
https://github.com/romulofer/fotometro-m5
```

---

<a id="ur"></a>
## اردو

<div dir="rtl">

**Fotômetro M5** فلم فوٹوگرافی کے لیے **آنے والی روشنی (incident light)** ناپنے والا میٹر ہے، جو M5StickC Plus اور BH1750 روشنی سینسر (GY-302 ماڈیول) سے بنا ہے۔ آپ ایکسپوژر کی تین قدروں (ISO، اپرچر، شٹر اسپیڈ) میں سے دو مقرر کرتے ہیں اور میٹر تیسری قدر نکالتا ہے۔

<img src="docs/images/tela-medicao.svg" alt="پیمائش کی اسکرین: ISO 400، f/5.6 اور حساب شدہ 1/250" width="300"/>

### خصوصیات

- تین موڈ: شٹر اسپیڈ، اپرچر یا ISO کا حساب۔
- 1/3 اسٹاپ کے پیمانے (ISO 6–6400، f/1–f/32، 30 سیکنڈ–1/4000)، ساتھ میں EV میں راؤنڈنگ کی غلطی۔
- نتیجہ پیمانے کی حد سے باہر ہو تو **OVER** / **UNDER**۔
- ہموار ڈفیوزر (کھلا سینسر) یا گنبد، دونوں کی الگ کیلیبریشن۔
- −3 سے +3 EV تک ایکسپوژر کمپنسیشن، 1/3 کے قدموں میں۔
- BH1750 خودکار رینج: تقریباً 0.1 lux سے سیدھی دھوپ تک۔
- مینو کھولے بغیر مقررہ قدروں کو جلدی بدلنا۔
- بےکاری پر ڈیپ سلیپ (5 سے 60 سیکنڈ، یا کبھی نہیں)؛ جاگنے پر پچھلی ریڈنگ اسکرین پر واپس آتی ہے۔
- سیاہ اور سبز اسکرین، قابلِ تبدیل چمک، خودکار گھماؤ۔
- اسکرین کی تحریر انگریزی یا پرتگالی میں (مینو LANGUAGE؛ طے شدہ انگریزی)۔
- ڈیبگ اسکرین پر بیٹری کی معلومات اور ڈیپ سلیپ میں اوسط کرنٹ۔

### سامان

| چیز | تعداد |
|---|---|
| M5StickC Plus | 1 |
| GY-302 ماڈیول (BH1750) | 1 |
| پرف بورڈ اور تاریں (یا GY-302 کی جگہ M5Stack کا سرکاری **Hat DLight**) | — |
| یا **اپنا PCB** (آرڈر کے لیے تیار Gerber، پن اور اسمبلی): [`hardware/placa-sensor`](hardware/placa-sensor/README.md) | — |
| 3D پرنٹ والے حصے: **ڈفیوزر ڈوم** اور کیمرے کے **کولڈ شو کے لیے اسٹینڈ** (STL، 3MF اور STEP): [`hardware/case`](hardware/case/README.md) | — |
| 4.7 kΩ ریزسٹر (اختیاری) | 1 |
| USB-C کیبل | 1 |

### کنکشن

فرم ویئر بطورِ طے شدہ اپنے بورڈ پر لگے GY-302 کو Stick کے **HAT کنیکٹر** سے جوڑ کر استعمال کرتا ہے۔

| GY-302 | M5StickC Plus |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | G0 |
| SDA | G26 |
| ADDR | GND |

- ADDR کو GND سے جوڑنا **ضروری** ہے (پتہ 0x23)۔ کھلا چھوڑنے پر سینسر 0x5C پر جواب دیتا ہے اور آلہ `SEM SENSOR` ("سینسر نہیں") دکھاتا ہے۔
- G0 بوٹ موڈ طے کرتا ہے: ری سیٹ کے وقت لو ہو تو Stick فلیشنگ موڈ میں چلا جاتا ہے۔ اسی لیے G0 پر SCL جاتا ہے۔ GY-302 پر پہلے سے 4.7 kΩ پُل اپ موجود ہیں؛ G0 اور 3V3 کے درمیان ایک اضافی 4.7 kΩ ریزسٹر اختیاری ہے۔
- **M5Stack کا سرکاری Hat DLight:** سیدھا HAT کنیکٹر میں لگتا ہے، بغیر تار یا سولڈر کے۔ اس کے پن الٹے ہیں (SDA G0، SCL G26)، مگر کچھ بدلنے کی ضرورت نہیں: فرم ویئر آن ہوتے وقت سینسر کو خود ڈھونڈ لیتا ہے۔
- متبادل کے طور پر **Grove پورٹ**: VCC ← 5 V، GND ← GND، SDA ← G32، SCL ← G33۔ یہ بھی خودبخود پہچانا جاتا ہے۔

### کمپائل اور فلیش

[PlatformIO](https://platformio.org/) کے ساتھ:

</div>

```sh
pio run -e m5stickc-plus -t upload   # compile and flash
pio test -e native                   # tests on the computer
```

<div dir="rtl">

تیار مشترکہ فائل `fotometro-m5-vX.Y.Z.bin` (جسے 0x0 سے فلیش کیا جاتا ہے) [releases](https://github.com/romulofer/fotometro-m5/releases) میں موجود ہے:

</div>

```sh
esptool.py --chip esp32 write_flash 0x0 fotometro-m5-v0.8.9.bin
```

<div dir="rtl">

### استعمال

| بٹن | کلک | لمبا دبانا |
|---|---|---|
| A (سامنے) | پیمائش | چمک کا اگلا درجہ |
| B (پہلو میں) | حساب والی قدر بدلنا | مینو کھولنا |
| PWR (پہلو میں) | مقررہ قدروں میں فوری تبدیلی (A: +1/3، B: −1/3) | 2 سیکنڈ آن، 6 سیکنڈ آف |

موضوع کی جگہ پر کھڑے ہوں اور سینسر کو **کیمرے کی طرف** رکھیں۔ مکمل دستی (پرتگالی میں): [`docs/manual-de-uso.pdf`](docs/manual-de-uso.pdf)۔

### کیلیبریشن

دوپہر کی تیز دھوپ میں نتیجہ f/16 اور شٹر 1/ISO کے قریب ہونا چاہیے (EV100 ≈ 15)۔ مینو میں ہر ڈفیوزر کی `CALIB` قدر کو ایڈجسٹ کریں اور کسی حوالہ جاتی لائٹ میٹر سے موازنہ کریں۔

### منصوبے کی مدد کریں

- **Buy Me a Coffee:** https://buymeacoffee.com/legendaryredfox
- **Pix** (صرف برازیل سے عطیات کے لیے)، کلید: `rsendoromulo@gmail.com`

دونوں QR کوڈ آلے کے `APOIE` مینو میں بھی نظر آتے ہیں۔

### لائسنس

کوڈ (فرم ویئر، ٹیسٹ، اسکرپٹ): **MIT**۔ ہارڈویئر، دستاویزات اور تصاویر: **CC BY 4.0**۔ مصنف کا حوالہ دیتے ہوئے اسے تجارتی استعمال سمیت آزادی سے استعمال، تبدیل اور دوبارہ تقسیم کیا جا سکتا ہے۔ انحصارات: [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) دیکھیں۔

حوالہ کیسے دیں:

</div>

```
Fotômetro M5 — Rômulo Fernandes Evangelista
https://github.com/romulofer/fotometro-m5
```

---

<a id="en"></a>
## English

**Fotômetro M5** is an **incident-light** meter for film photography, built with an M5StickC Plus and a BH1750 light sensor (GY-302 module). You fix two of the three exposure settings (ISO, aperture, shutter speed) and the meter calculates the third.

<img src="docs/images/tela-medicao.svg" alt="Measurement screen: ISO 400, f/5.6 and a calculated 1/250" width="300"/>

### Features

- Three modes: calculates the shutter speed, the aperture or the ISO.
- Third-stop scales (ISO 6–6400, f/1–f/32, 30 s–1/4000), with the rounding error in EV.
- **OVER** / **UNDER** when the result is past the end of the scale.
- Flat diffuser (bare sensor) or dome, each with its own calibration.
- Exposure compensation from −3 to +3 EV, in thirds.
- BH1750 auto-range: from ~0.1 lux to direct sunlight.
- Quick edit of the fixed values without opening the menu.
- Deep sleep after inactivity (5 to 60 s, or never); on wake, the last reading is back on screen.
- Black-and-green screen, adjustable brightness, automatic rotation.
- On-screen text in English or Portuguese (LANGUAGE menu item; English by default).
- Debug screen with the battery and the average deep-sleep current.

### Parts

| Item | Qty |
|---|---|
| M5StickC Plus | 1 |
| GY-302 module (BH1750) | 1 |
| Perfboard and wires (or the official M5Stack **Hat DLight** instead of the GY-302) | — |
| Or the **custom PCB** (Gerbers ready to order, pinout and assembly): [`hardware/placa-sensor`](hardware/placa-sensor/README.md) | — |
| 3D-printed parts: **diffuser dome** and **cold-shoe stand** for the camera (STL, 3MF and STEP): [`hardware/case`](hardware/case/README.md) | — |
| 4.7 kΩ resistor (optional) | 1 |
| USB-C cable | 1 |

### Wiring

By default, the firmware expects a GY-302 on a home-made board, on the Stick's **HAT header**.

| GY-302 | M5StickC Plus |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL | G0 |
| SDA | G26 |
| ADDR | GND |

- ADDR **must** go to GND (address 0x23). Left floating, the sensor answers at 0x5C and the device shows `SEM SENSOR` ("no sensor").
- G0 selects the boot mode: low at reset puts the Stick in download mode. That is why it carries SCL. The GY-302 already has 4.7 kΩ pull-ups; an extra 4.7 kΩ between G0 and 3V3 is optional.
- **Official M5Stack Hat DLight:** plugs straight into the HAT header, no wires or soldering. Its pins are the other way round (SDA G0, SCL G26), but there is nothing to change: the firmware finds the sensor by itself at boot.
- Alternative, the **Grove port**: VCC → 5 V, GND → GND, SDA → G32, SCL → G33. Also detected automatically.

### Build and flash

With [PlatformIO](https://platformio.org/):

```sh
pio run -e m5stickc-plus -t upload   # build and flash
pio test -e native                   # tests on the computer
```

The ready-made merged image, `fotometro-m5-vX.Y.Z.bin` (one file, flashed at 0x0), is on the [releases](https://github.com/romulofer/fotometro-m5/releases) page:

```sh
esptool.py --chip esp32 write_flash 0x0 fotometro-m5-v0.8.9.bin
```

### How to use

| Button | Click | Long |
|---|---|---|
| A (front) | measure | next brightness level |
| B (side) | change the calculated setting | open the menu |
| PWR (side) | quick edit of the fixed values (A: +1/3, B: −1/3) | 2 s on, 6 s off |

Stand where the subject is and point the sensor **at the camera**. Full manual (in Portuguese): [`docs/manual-de-uso.pdf`](docs/manual-de-uso.pdf).

### Calibration

At noon in full sun, the result should be close to f/16 at 1/ISO (EV100 ≈ 15). Adjust the `CALIB` item of each diffuser in the menu and compare with a reference meter.

### Support the project

- **Buy Me a Coffee:** https://buymeacoffee.com/legendaryredfox
- **Pix** (donations from Brazil only), key: `rsendoromulo@gmail.com`

Both QR codes are also on the device, in the `APOIE` menu.

### License

Code (firmware, tests, scripts): **MIT**. Hardware, documentation and images: **CC BY 4.0**. Use, modify and redistribute freely, commercially too, as long as you credit the author. Dependencies: see [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

How to cite:

```
Fotômetro M5 — Rômulo Fernandes Evangelista
https://github.com/romulofer/fotometro-m5
```
