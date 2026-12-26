using System;
using System.Drawing;
using System.Windows.Forms;

// Local test fixture using the same common control class as Explorer's icon view.
class Icons : Form {
    readonly ListView list=new ListView {Dock=DockStyle.Fill, View=View.LargeIcon,MultiSelect=true,AutoArrange=false};
    readonly Label status=new Label {Dock=DockStyle.Bottom,Height=50,TextAlign=ContentAlignment.MiddleCenter};
    int down,up,dbl,drag;
    void Report() {
        status.Text=String.Format("Down {0}    Up {1}    Selected {2}    Double {3}    Drag {4}",down,up,list.SelectedItems.Count,dbl,drag);
    }
    Icons(){
        Text="Cat Cursor • Icon test";ClientSize=new Size(640,420);StartPosition=FormStartPosition.CenterScreen;
        Font=new Font("Segoe UI",12);
        var images=new ImageList{ImageSize=new Size(40,40),ColorDepth=ColorDepth.Depth32Bit};
        images.Images.Add(SystemIcons.Application);list.LargeImageList=images;
        Controls.Add(list);Controls.Add(status);
        Shown+=delegate{
            for(int i=0;i<3;i++)list.Items.Add(new ListViewItem("Item "+(i+1),0){Position=new Point(85+145*i,105)});
            Report();
        };
        list.MouseDown+=delegate{down++;Report();};
        list.MouseUp+=delegate{up++;Report();};
        list.DoubleClick+=delegate{dbl++;Report();};
        list.ItemDrag+=delegate{drag++;Report();};
        list.SelectedIndexChanged+=delegate{Report();};
    }
    [STAThread]static void Main(){Application.EnableVisualStyles();Application.Run(new Icons());}
}
