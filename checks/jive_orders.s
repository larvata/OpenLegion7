.set JIVE_ORDERS,1
.ifdef PROFILE_ORDERS
.include "orders_loop.s"
.else
.include "window_orders.s"
.endif

# Only supply alternate profile fields when the PE requested that
# file. The last-mission check at 0x41d44e is outside these openings.
jive_path:
.asciz "C:\\data\\jivmis.ini"
jive_check:
push %esi
push %edi
mov %eax,%esi
mov $(0x100020+jive_path-loading_base),%edi
call same_string
pop %edi
pop %esi
jne failed
ret
