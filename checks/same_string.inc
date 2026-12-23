same_string:
mov (%esi),%cl
cmp (%edi),%cl
jne 1f
inc %esi
inc %edi
test %cl,%cl
jne same_string
1:
ret
