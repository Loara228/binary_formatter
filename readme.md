
# BinaryFormatter

Библиотека для сериализации и десериализации данных в двоичном формате.  Расположение байт - little endian.

Формат данных:

```
Struct {
    [u16]       Длина
    [tag]       Название типа пакета
    ...
}
```

## Установка на Linux

```bash
# Установка в /usr/local
sudo make install
# Или установка в определенную директорию
make install PREFIX=$HOME/.local
```

## Типы данных
- u8, u16, u32, u64
- i8, i16, i32, i64
- f32, f64
- str
- tag
- data

## Тестирование

```bash
gcc -Wall -Wextra -g -fsanitize=address,undefined -I./src \\
    tests/main.c \\
    src/binary_float.c \\
    src/binary_writer.c \\
    src/binary_reader.c \\
    src/binary_formatter.c \\
    -o tests/test_bin && \\
./tests/test_bin &&
echo $?
```


<hr>

Проект выкорчеван из другого репозитория.<br>
Основные комиты до переноса:

- [19a7f4d](https://github.com/Loara228/devhub/commit/19a7f4d836e090709c3234b5f4d28251e09edaa1)
- [2c65e9a](https://github.com/Loara228/devhub/commit/2c65e9ad34324aacb4d9319f02f65621f3811d44)
- [7f5100b](https://github.com/Loara228/devhub/commit/7f5100b825acf86b29922b025bcdc9a8a7ac1118)
- [2856a34](https://github.com/Loara228/devhub/commit/2856a3471a98ca1a053d45e4d15d62631563042e)
- [7e58a6d](https://github.com/Loara228/devhub/commit/7e58a6d8d70f3894ca8c98d13ade31e46ca387c2)

<!-- 
- str: u16 в начале для определения размера, далее строка UTF-8
- tag (сишная строка, UTF-8, нулевой байт)
- data (u16 в начале для определения размера, далее байты) -->
