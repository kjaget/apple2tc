        org     $300
        jsr     region_a
        jsr     region_b
        jmp     done

        org     $380
done:   jmp     done

        org     $400
region_a:
        jmp     region_a

        org     $500
region_b:
        jmp     region_b
