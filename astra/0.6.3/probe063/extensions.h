// SPDX-License-Identifier: MIT
static int extension_pos(const VkExtensionProperties *list, uint32_t n, const char *wanted) {
   for (uint32_t i = 0; i < n; ++i)
      if (strcmp(list[i].extensionName, wanted) == 0) return (int)i + 1;
   return 0;
}
