#include "byte_value.h"

#include <stdint.h>
#include <stddef.h>

bool byte_value_parse(const char *text, uint8_t *value)
{
  if ((text == NULL) || (value == NULL))
  {
    return false;
  }

  const bool hexadecimal = text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
  const char *digits = hexadecimal ? text + 2 : text;
  if (*digits == '\0')
  {
    return false;
  }

  const unsigned base = hexadecimal ? 16U : 10U;
  unsigned parsed_value = 0;
  for (; *digits; ++digits)
  {
    const unsigned char c = (unsigned char)*digits;
    unsigned digit;
    if (c >= '0' && c <= '9')
    {
      digit = c - '0';
    }
    else if (hexadecimal && c >= 'a' && c <= 'f')
    {
      digit = c - 'a' + 10U;
    }
    else if (hexadecimal && c >= 'A' && c <= 'F')
    {
      digit = c - 'A' + 10U;
    }
    else
    {
      return false;
    }
    parsed_value = parsed_value * base + digit;
    if (parsed_value > UINT8_MAX)
    {
      return false;
    }
  }

  *value = (uint8_t)parsed_value;

  return true;
}
