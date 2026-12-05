;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                             ;;
;; Copyright (C) KolibriOS team 2026. All rights reserved.     ;;
;; Distributed under terms of the GNU General Public License   ;;
;;                                                             ;;
;;              GNU GENERAL PUBLIC LICENSE                     ;;
;;                 Version 2, June 1991                        ;;
;;                                                             ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;


; 24x24, one bit per pixel: X is the icon colour
macro icon_rows [row]
{
 forward
  local bits, c
  virtual at 0
    db row
    bits = 0
    repeat $
      load c byte from % - 1
      bits = bits shl 1
      if c = 'X'
        bits = bits or 1
      end if
    end repeat
  end virtual
  db bits shr 16, (bits shr 8) and 0xFF, bits and 0xFF
}

media_icons                     dd icon_file, icon_image, icon_audio, icon_video
icon_file:
        icon_rows '........................', \
                  '....XXXXXXXXXXX.........', \
                  '....XXXXXXXXXXXX........', \
                  '....XX.......XXXX.......', \
                  '....XX.......XX.XX......', \
                  '....XX.......XX..XX.....', \
                  '....XX.......XX...XX....', \
                  '....XX.......XXXXXXXX...', \
                  '....XX.......XXXXXXXX...', \
                  '....XX..............XX..', \
                  '....XX..............XX..', \
                  '....XX..XXXXXXXXXX..XX..', \
                  '....XX..............XX..', \
                  '....XX..XXXXXXXXXX..XX..', \
                  '....XX..............XX..', \
                  '....XX..XXXXXXXXXX..XX..', \
                  '....XX..............XX..', \
                  '....XX..XXXXXX......XX..', \
                  '....XX..............XX..', \
                  '....XX..............XX..', \
                  '....XXXXXXXXXXXXXXXXXX..', \
                  '....XXXXXXXXXXXXXXXXXX..', \
                  '........................', \
                  '........................'

icon_image:
        icon_rows '........................', \
                  '........................', \
                  '........................', \
                  '.XXXXXXXXXXXXXXXXXXXXXX.', \
                  '.XXXXXXXXXXXXXXXXXXXXXX.', \
                  '.XX..................XX.', \
                  '.XX...........XXX....XX.', \
                  '.XX..........XXXXX...XX.', \
                  '.XX..........XXXXX...XX.', \
                  '.XX...........XXX....XX.', \
                  '.XX..................XX.', \
                  '.XX.......X..........XX.', \
                  '.XX......XXX.........XX.', \
                  '.XX.....XXXXX....X...XX.', \
                  '.XX....XXXXXXX..XXX..XX.', \
                  '.XX...XXXXXXXXXXXXXX.XX.', \
                  '.XX..XXXXXXXXXXXXXXXXXX.', \
                  '.XXXXXXXXXXXXXXXXXXXXXX.', \
                  '.XXXXXXXXXXXXXXXXXXXXXX.', \
                  '.XXXXXXXXXXXXXXXXXXXXXX.', \
                  '........................', \
                  '........................', \
                  '........................', \
                  '........................'

icon_audio:
        icon_rows '........................', \
                  '..................XXX...', \
                  '..............XXXXXXX...', \
                  '..........XXXXXXXXXXX...', \
                  '.........XXXXXXXXX.XX...', \
                  '.........XXXXX.....XX...', \
                  '.........XX........XX...', \
                  '.........XX........XX...', \
                  '.........XX........XX...', \
                  '.........XX........XX...', \
                  '.........XX........XX...', \
                  '.........XX........XX...', \
                  '.........XX........XX...', \
                  '.........XX....XXXXXX...', \
                  '.........XX...XXXXXXX...', \
                  '.....XXXXXX..XXXXXXXX...', \
                  '....XXXXXXX..XXXXXXXX...', \
                  '...XXXXXXXX..XXXXXXX....', \
                  '...XXXXXXXX...XXXXX.....', \
                  '...XXXXXXX..............', \
                  '....XXXXX...............', \
                  '........................', \
                  '........................', \
                  '........................'

icon_video:
        icon_rows '........................', \
                  '........................', \
                  '........................', \
                  '.XXXXXXXXXXXXXXXXXXXXXX.', \
                  '.XX..XX..XX..XX..XX..XX.', \
                  '.XXXXXXXXXXXXXXXXXXXXXX.', \
                  '.XX..................XX.', \
                  '.XX......X...........XX.', \
                  '.XX......XXX.........XX.', \
                  '.XX......XXXXX.......XX.', \
                  '.XX......XXXXXXX.....XX.', \
                  '.XX......XXXXXXXXX...XX.', \
                  '.XX......XXXXXXX.....XX.', \
                  '.XX......XXXXX.......XX.', \
                  '.XX......XXX.........XX.', \
                  '.XX......X...........XX.', \
                  '.XX..................XX.', \
                  '.XXXXXXXXXXXXXXXXXXXXXX.', \
                  '.XX..XX..XX..XX..XX..XX.', \
                  '.XXXXXXXXXXXXXXXXXXXXXX.', \
                  '........................', \
                  '........................', \
                  '........................', \
                  '........................'
