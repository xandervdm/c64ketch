10 print "basic v2       seconds"
20 t=ti
30 for i=1 to 2000
40 next
50 n$="empty loop":gosub 900
100 t=ti
110 i=0:s=0
120 if i>=1000 then 160
130 i=i+1
140 s=s+i
150 goto 120
160 n$="adding up ":gosub 900
200 t=ti:s=0
210 for i=1 to 500
220 s=s+i*1.15
230 next
240 n$="money     ":gosub 900
300 t=ti:n=0
310 for i=1 to 1000
320 if i>500 and i<>700 then n=n+1
330 next
340 n$="conditions":gosub 900
400 t=ti
410 for i=1 to 500
420 p=i:gosub 800:s=r
430 next
440 n$="functions ":gosub 900
500 t=ti
510 for j=1 to 5
520 a$=""
530 for i=1 to 200
540 a$=a$+"x"
550 next
560 next
570 n$="joining   ":gosub 900
600 t=ti:n=0
610 for i=1 to 500
620 if left$(mid$("abcdefgh",3,4),2)="cd" then n=n+1
630 next
640 n$="texts     ":gosub 900
650 end
800 r=p*2
810 return
900 t=ti-t
910 print n$;int(t/60*100+.5)/100
920 return
