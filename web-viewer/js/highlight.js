/* ============ C++ 语法高亮 ============ */
(function () {
  'use strict';

  const KW = new Set(('alignas alignof and and_eq asm auto bitand bitor bool break case catch char '
    + 'char8_t char16_t char32_t class compl concept const consteval constexpr constinit const_cast '
    + 'continue decltype default delete do double dynamic_cast else enum explicit export extern false '
    + 'final float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr '
    + 'operator or or_eq private protected public register reinterpret_cast requires return short signed '
    + 'sizeof static static_assert static_cast struct switch template this thread_local true try typedef '
    + 'typeid typename union unsigned using virtual void volatile wchar_t while xor xor_eq').split(/\s+/));
  const TY = new Set(['ll','ull','i64','u64','size_t','ssize_t','ptrdiff_t','int8_t','int16_t','int32_t','int64_t','uint8_t','uint16_t','uint32_t','uint64_t','string','vector','pair','map','set','multiset','unordered_map','unordered_set','queue','deque','stack','priority_queue','bitset','array','tuple','optional']);

  function esc(s) {
    return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }

  function highlightCpp(src) {
    const re = /(\/\/[^\n]*|\/\*[\s\S]*?\*\/)|(#(?:include|define|ifdef|ifndef|endif|pragma|if|elif|else|undef)\b[^\n]*)|("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')|(0x[0-9a-fA-F]+|\b\d+\.?\d*(?:[eE][+-]?\d+)?[fFlLuU]*)|(\b[A-Za-z_]\w*(?=\s*\())|(\b[A-Za-z_]\w*\b)|([{}()\[\]<>;=+\-*/%&|^!~?:.,]+)|(\s+)|(.)/g;
    let out = '', m;
    while ((m = re.exec(src))) {
      const [tok, cm, pp, str, num, fn, id, op, sp, other] = m;
      if (cm) out += `<span class="tok-cm">${esc(cm)}</span>`;
      else if (pp) out += `<span class="tok-pp">${esc(pp)}</span>`;
      else if (str) out += `<span class="tok-str">${esc(str)}</span>`;
      else if (num) out += `<span class="tok-num">${esc(num)}</span>`;
      else if (fn) out += `<span class="tok-fn">${esc(fn)}</span>`;
      else if (id) out += KW.has(id) ? `<span class="tok-kw">${esc(id)}</span>` : TY.has(id) ? `<span class="tok-type">${esc(id)}</span>` : esc(id);
      else if (op) out += `<span class="tok-op">${esc(op)}</span>`;
      else out += esc(tok);
    }
    return out;
  }

  function highlight(el) {
    if (!el || el.dataset.hl) return;
    el.dataset.hl = '1';
    el.innerHTML = highlightCpp(el.textContent);
  }

  window.HL = { highlight, highlightCpp };
})();
